/* ANXINST.C: ANNEX installer state machine, file installation, and
 * configuration merging. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dir.h>
#include <dos.h>
#include <mem.h>
#include <sys\stat.h>
#include <gcomm.h>

#ifdef ANXINST_108
#define ANX_VERSION "1.08"
#else
#define ANX_VERSION "1.06"
#endif

extern void free_decomp_tables(void);
extern int init_decomp(int (*fn)(void));
extern int read_decomp(unsigned char *buf, unsigned int len);

#define FLG_NOSEARCH 0x01
#define FLG_DSTDIR   0x02
#define FLG_SRCDIR   0x04
#define FLG_VERSET   0x08
#define FLG_NOBACK   0x10
#define FLG_BAKDIR   0x20
#define FLG_NOVER    0x40

struct msg_idx {
    char name[9]; /* Option keyword in the old message file. */
    long pos; /* Offset of the option in the old message file. */
    unsigned int len; /* Length of the indexed option. */
};

struct reason_ent {
    char code[5]; /* Reason code used by the catalog merge. */
    char desc[45]; /* Explanation of the change shown to the operator. */
};

int step = 0; /* Current installer state. */
int prev_step = 0; /* Previously displayed installer state. */
int flags = 0; /* Command-line and configuration selections. */
char batfile[256] = ""; /* Path of the batch file assembled during installation. */
int ver_mode = 1; /* Version-check mode selected for the install. */
int do_backup = 1; /* Whether to back up the files being replaced. */
FILE *logfp = NULL; /* Installer log stream, when available. */
int num_dirs = 0; /* Number of destination paths read from the package. */
int file_time = -1; /* Packed time carried forward when copying a file. */
int file_date = -1; /* Packed date carried forward when copying a file. */
char target_name[40] = "Worldgroup"; /* Name of the BBS platform shown in installer prompts. */

struct reason_ent merge_reasons[] = { /* Descriptions keyed by catalog merge reason. */
    { "FUNC", "Option is used differently" },
    { "ENUM", "Option has different choices" },
    { "FMAT", "%-symbols have changed" },
    { "TVAR", "Text variable has changed" },
    { "TYPO", "Significant typo/omission fixed" },
    { "CNTS", "Message has changed significantly" },
    { "",     "Unknown reason" }
};

struct msg_idx *msg_table = NULL; /* Index of options in the existing message file. */
char *merge_buf = NULL; /* Working buffer for copying existing option values. */
char *prog_saved_scn = NULL; /* Saved screen used while updating the progress display. */

char *orig_scn; /* Console contents saved before the installer starts. */
char *scn_bg; /* Installer background screen. */
char *scn_pop; /* Screen data for installer popups. */
char *scn_prog; /* Screen data for the progress indicator. */
char *scn_conf; /* Screen data for confirmation prompts. */
char *scn_view; /* Screen data for the text viewer. */
char ini_path[256]; /* Path of the package configuration file. */
char log_path[256]; /* Path of the install log. */
char src_dir[128]; /* Directory containing the install package. */
char dst_dir[128]; /* Directory receiving the installed files. */
char bak_dir[128]; /* Directory receiving backups of replaced files. */
char (*dest_dirs)[64]; /* List of package destination subdirectories. */
char linebuf[512]; /* Shared buffer for reading configuration and text lines. */
char tmp1[256]; /* Shared temporary path and text buffer. */
char tmp2[256]; /* Second shared temporary path and text buffer. */
int num_msgs; /* Number of options indexed in the old catalog. */
int old_msg_ver; /* Version read from the existing message catalog. */
FILE *old_msg_fp; /* Existing message catalog opened for merging. */
FILE *decomp_fp; /* Installer input stream read by the decompressor. */

void error_msg(char *msg);
int copy_file(char *src, char *dst, int mode);

/* Index the options in the existing message file for merging. */
int scan_old_msg(char *fname)
{
    int in_opt = 0;
    long pos = 0;
    char optname[10];
    char *tok;
    int major;
    int minor;
    int lineno = 0;

    old_msg_fp = fopen(fname, "rb");
    if (!old_msg_fp) {
        return 0;
    }

    if (!msg_table) {
        msg_table = (struct msg_idx *)alcmem(1024 * sizeof(struct msg_idx));
    }
    setmem(msg_table, 1024 * sizeof(struct msg_idx), 0);
    num_msgs = 0;
    old_msg_ver = 0;

    for (;;) {
        pos = ftell(old_msg_fp);
        if (!fgets(linebuf, 512, old_msg_fp)) {
            break;
        }
        lineno++;
        if (!in_opt && sameto(" [ANXMERGE", linebuf)) {
            strtok(linebuf, " \t\r\n");
            strtok(NULL, " \t\r\n");
            tok = strtok(NULL, " \t\r\n");
            if (sscanf(tok, "%d.%d", &major, &minor) != 2) {
                sprintf(linebuf, "Can't get version for %s", fname);
                error_msg(linebuf);
            }
            old_msg_ver = (major << 8) + minor;
            continue;
        }
        if (!in_opt && isspace(linebuf[0])) {
            continue;
        }
        if (!in_opt) {
            if (num_msgs == 1024) {
                sprintf(linebuf, "Too many messages in %s", fname);
                error_msg(linebuf);
                fclose(old_msg_fp);
                return -1;
            }
            if (!isalnum(linebuf[0])) {
                sprintf(linebuf, "Invalld option after %s %s:%d\n", optname, fname, lineno);
                error_msg(linebuf);
                fclose(old_msg_fp);
                return -1;
            }
            for (major = 0; major < 9 && !isspace(linebuf[major]); major++) {
                optname[major] = linebuf[major];
            }
            optname[major] = '\0';
            if (major == 9) {
                sprintf(linebuf, "Option name %s too long %s:%d\n", optname, fname, lineno);
                error_msg(linebuf);
                fclose(old_msg_fp);
                return -1;
            }
            stzcpy(msg_table[num_msgs].name, optname, 9);
            while (linebuf[major] != '\0' && linebuf[major] != '{') {
                major++;
            }
            if (linebuf[major] == '\0') {
                sprintf(linebuf, "No start '{' for option %s %s:%d\n", optname, fname, lineno);
                error_msg(linebuf);
                fclose(old_msg_fp);
                return -1;
            }
            msg_table[num_msgs].pos = pos + major + 1;
            in_opt = 1;
        }
        for (major = 0; linebuf[major] != '\0'; major++) {
            if (linebuf[major] != '}' || (major != 0 && linebuf[major - 1] == '~')) {
                continue;
            }
            msg_table[num_msgs].len = (unsigned int)(pos + major - msg_table[num_msgs].pos);
            num_msgs++;
            in_opt = 0;
            break;
        }
    }
    return 1;
}

/* Copy an existing option value into the merged message catalog. */
int write_old_opt(FILE *outfp, char *optname, int new_ver)
{
    int i;

    for (i = 0; i < num_msgs; i++) {
        if (sameas(optname, msg_table[i].name)) {
            break;
        }
    }
    if (i == num_msgs) {
        return 0;
    }
    if (new_ver > old_msg_ver) {
        return -1;
    }
    fseek(old_msg_fp, msg_table[i].pos, 0);
    fread(merge_buf, 1, msg_table[i].len, old_msg_fp);
    fwrite(merge_buf, 1, msg_table[i].len, outfp);
    return 1;
}

/* Perform the option and message merge for an existing catalog. */
int merge_msg_work(char *src, char *tmpdst, char *realdst)
{
    FILE *infp;
    FILE *outfp;
    int in_opt = 0;
    long opt_start = 0;
    long prev_end = 0;
    char optname[10];
    char reason[6];
    int new_ver = 0;
    long line_pos = 0;
    long saved_pos;
    int changes = 0;
    char *tok;
    int i;
    int j;

    if (!msg_table) {
        return copy_file(src, tmpdst, 1);
    }
    if (!num_msgs) {
        free(msg_table);
        msg_table = NULL;
        return copy_file(src, tmpdst, 1);
    }

    outfp = fopen(tmpdst, "wb");
    if (!outfp) {
        sprintf(linebuf, "Can't merge to %s!", tmpdst);
        error_msg(linebuf);
        return 0;
    }
    infp = fopen(src, "rb");
    if (!infp) {
        sprintf(linebuf, "Can't merge from %s!", src);
        error_msg(linebuf);
        return 0;
    }

    merge_buf = alczer(32767);
    fprintf(logfp, "\tmerged %s into %s\n", src, realdst);

    for (;;) {
        line_pos = ftell(infp);
        if (!fgets(linebuf, 512, infp)) {
            break;
        }
        if (!in_opt && sameto(" [NEW", linebuf)) {
            strtok(linebuf, " \t\r\n");
            tok = strtok(NULL, " \t\r\n");
            stzcpy(reason, tok, 5);
            tok = strtok(NULL, " \t\r\n");
            if (sscanf(tok, "%d.%d", &i, &j) != 2) {
                i = j = 127;
            }
            new_ver = (i << 8) + j;
            continue;
        }
        if (!in_opt && isspace(linebuf[0])) {
            continue;
        }
        if (!in_opt) {
            if (!isalnum(linebuf[0])) {
                sprintf(linebuf, "Invalld option after %s in %s!\n", optname, src);
                error_msg(linebuf);
                fclose(old_msg_fp);
                fclose(infp);
                fclose(outfp);
                free(merge_buf);
                return 0;
            }
            for (i = 0; i < 9 && !isspace(linebuf[i]); i++) {
                optname[i] = linebuf[i];
            }
            optname[i] = '\0';
            if (i == 9) {
                sprintf(linebuf, "Option name %s in %s is too long!\n", optname, src);
                error_msg(linebuf);
                fclose(old_msg_fp);
                fclose(infp);
                fclose(outfp);
                free(merge_buf);
                return 0;
            }
            while (linebuf[i] != '\0' && linebuf[i] != '{') {
                i++;
            }
            if (linebuf[i] == '\0') {
                sprintf(linebuf, "No start '{' for option %s in %s!\n", optname, src);
                error_msg(linebuf);
                fclose(old_msg_fp);
                fclose(infp);
                fclose(outfp);
                free(merge_buf);
                return 0;
            }
            opt_start = line_pos + i + 1;
            in_opt = 1;
            saved_pos = ftell(infp);
            fseek(infp, prev_end, 0);
            i = (int)(opt_start - prev_end);
            fread(merge_buf, 1, i, infp);
            j = fwrite(merge_buf, 1, i, outfp);
            if (j < i) {
                sprintf(linebuf, "Can't write to %s!", tmpdst);
                error_msg(linebuf);
                fclose(old_msg_fp);
                fclose(infp);
                fclose(outfp);
                free(merge_buf);
                return 0;
            }
            fseek(infp, saved_pos, 0);
        }
        for (i = 0; linebuf[i] != '\0'; i++) {
            if (linebuf[i] == '}' && (i == 0 || linebuf[i - 1] != '~')) {
                break;
            }
        }
        if (linebuf[i] == '\0') {
            continue;
        }
        prev_end = line_pos + i;
        saved_pos = ftell(infp);
        i = write_old_opt(outfp, optname, new_ver);
        if (i == 0) {
            new_ver = 0;
        }
        if (i <= 0) {
            changes++;
            fseek(infp, opt_start, 0);
            i = (int)(prev_end - opt_start);
            fread(merge_buf, 1, i, infp);
            j = fwrite(merge_buf, 1, i, outfp);
            if (j < i) {
                sprintf(linebuf, "Can't write to %s!", tmpdst);
                error_msg(linebuf);
                fclose(old_msg_fp);
                fclose(infp);
                fclose(outfp);
                free(merge_buf);
                return 0;
            }
            if (new_ver) {
                for (i = 0; merge_reasons[i].code[0] != '\0'; i++) {
                    if (sameas(merge_reasons[i].code, reason)) {
                        break;
                    }
                }
                fprintf(logfp, "\t\tchanged %-08s (%s)\n", optname, merge_reasons[i].desc);
            } else {
                fprintf(logfp, "\t\tadded   %-08s\n", optname);
            }
        }
        fseek(infp, saved_pos, 0);
        in_opt = 0;
        new_ver = 0;
    }

    fseek(infp, prev_end, 0);
    i = (int)(line_pos - prev_end);
    fread(merge_buf, 1, i, infp);
    j = fwrite(merge_buf, 1, i, outfp);
    if (j < i) {
        sprintf(linebuf, "Can't write to %s!", tmpdst);
        error_msg(linebuf);
        fclose(old_msg_fp);
        fclose(infp);
        fclose(outfp);
        free(merge_buf);
        return 0;
    }
    free(merge_buf);
    free(msg_table);
    msg_table = NULL;
    if (!changes) {
        fprintf(logfp, "\t\t(no changes)\n");
    }
    fclose(old_msg_fp);
    fclose(infp);
    fclose(outfp);
    return 1;
}

/* Show an installer error and record it in the log when available. */
void error_msg(char *msg)
{
    char *saved;

    saved = alcmem(4000);
    if (logfp) {
        fprintf(logfp, "ERROR: %s\n", msg);
    }
    movmem(frzseg(), saved, 4000);
    cursiz(NOCURS);
    explodeto(scn_pop, 0, 16, 60, 18, 5, 3);
    sstatr(79);
    prat(2, 1, msg);
    getch();
    cursiz(LILCURS);
    movmem(saved, frzseg(), 4000);
    free(saved);
}

/* Update the install progress display and log the current step title. */
void show_progress(char *title, int cur, int max)
{
    char pct[6]; /* Formatted percent displayed next to the progress bar. */
    int bars; /* Number of positions to fill in the progress bar. */
    int i;

    if (logfp && title) {
        fprintf(logfp, "%s\n", title);
    }
    if (!prog_saved_scn) {
        prog_saved_scn = alcmem(4000);
    }
    if (cur == 0) {
        movmem(frzseg(), prog_saved_scn, 4000);
        explodem = 0;
        explodeto(scn_prog, 0, 19, 45, 23, 17, 18);
        explodem = 1;
    } else if (cur < 0) {
        movmem(prog_saved_scn, frzseg(), 4000);
        return;
    }
    if (title) {
        proff(17, 18);
        sstatr(31);
        prat(2, 1, "%-42.42s", title);
    }
    sprintf(pct, "%3ld%%", ((long)cur * 100L) / (long)max);
    bars = (int)(((long)cur * 42L) / (long)max);
    for (i = 1; i <= 42; i++) {
        sstatr(i <= bars ? 48 : 3);
        if (i >= 20 && i <= 23) {
            prat(i + 1, 3, "%c", pct[i - 20]);
        } else {
            prat(i + 1, 3, " ");
        }
    }
}

/* Read the installation settings from the package INI file. */
int read_ini(char *fname, char *section, char *key, char *out, int maxlen)
{
    FILE *fp;
    int found = 0;
    char *p;
    int i;
    char buf[256];

    *out = '\0';
    fp = fopen(fname, "rt");
    if (!fp) {
        return 0;
    }
    while (fgets(buf, 256, fp)) {
        if (sameto(section, buf)) {
            found = 1;
            break;
        }
    }
    if (!found) {
        fclose(fp);
        return 0;
    }
    while (fgets(buf, 256, fp)) {
        if (sameto(key, buf)) {
            p = buf + strlen(key);
            for (i = 0; i < maxlen; i++) {
                if (*p == ';' || *p == '\t' || *p == '\r' || *p == '\n' || *p == '\0') {
                    break;
                }
                *out++ = *p++;
            }
            p = out - 1;
            while (i && isspace(*p)) {
                p--;
                i--;
            }
            p++;
            *p = '\0';
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

/* Append a command to the post-install batch file. */
int append_bat(char *cmd)
{
    FILE *fp;

    fp = fopen(batfile, "at");
    if (!fp) {
        error_msg("Can't open post-install batch file!");
        return 0;
    }
    fprintf(fp, "%s\n", cmd);
    fclose(fp);
    return 1;
}

/* Create the parent directories needed for an installer path. */
int make_dir_tree(char *path)
{
    struct fndblk fb;
    int i;
    int slash_cnt = 0;

    if (!dskfre(path[0] - '@')) {
        sprintf(linebuf, "Can't make directory on drive %c:", path[0]);
        error_msg(linebuf);
        return 0;
    }
    setmem(linebuf, 512, 0);
    for (i = 0; path[i] != '\0'; i++) {
        linebuf[i] = path[i];
        if (path[i] != '\\') {
            continue;
        }
        if (!slash_cnt++) {
            continue;
        }
        linebuf[i] = '\0';
        if (fnd1st(&fb, linebuf, 0x10)) {
        } else {
            if (mkdir(linebuf)) {
                sprintf(tmp1, "Error creating %s", linebuf);
                error_msg(tmp1);
                return 0;
            } else {
                fprintf(logfp, "\tcreated directory %s\n", linebuf);
            }
        }
        linebuf[i] = path[i];
    }
    linebuf[i] = '\0';
    if (fnd1st(&fb, linebuf, 0x10)) {
        return 1;
    }
    if (mkdir(linebuf)) {
        sprintf(tmp1, "Error creating %s", linebuf);
        error_msg(tmp1);
        return 0;
    } else {
        fprintf(logfp, "\tcreated directory %s\n", linebuf);
    }
    return 1;
}

/* Copy an installer file and report any I/O failure. */
int copy_file(char *src, char *dst, int mode)
{
    char *buf;
    FILE *infp;
    FILE *outfp;
    int nread;
    int nwritten;

    if (sameas(src, dst)) {
        sprintf(linebuf, "Can't copy %s to itself!", src);
        error_msg(linebuf);
    }
    infp = fopen(src, "rb");
    if (!infp) {
        if (mode) {
            sprintf(linebuf, "Can't copy from %s!", src);
            error_msg(linebuf);
            return 0;
        }
        return 1;
    }
    outfp = fopen(dst, "wb");
    if (!outfp) {
        sprintf(linebuf, "Can't copy to %s!", dst);
        error_msg(linebuf);
        fclose(infp);
        return 0;
    }
    buf = alcmem(32767);
    do {
        nread = fread(buf, 1, 32767, infp);
        if (nread > 0) {
            nwritten = fwrite(buf, 1, nread, outfp);
            if (nwritten < nread) {
                sprintf(linebuf, "Can't write to %s!", dst);
                error_msg(linebuf);
                fclose(infp);
                fclose(outfp);
                free(buf);
                return 0;
            }
        }
    } while (nread == 32767);
    free(buf);
    fclose(infp);
    fclose(outfp);
    setdtd(dst, file_time, file_date);
    if (mode >= 0) {
        fprintf(logfp, "\tcopied %s to %s\n", src, dst);
    }
    return 1;
}

/* Read the DLL version marker used by the installer. */
long get_dll_ver(char *fname, char *verstr)
{
    static char tag[16] = "[[[DLLVERSION=";
    char *p;
    char *q;
    FILE *fp;
    char buf[64];
    int i;

    *verstr = '\0';
    fp = fopen(fname, "rb");
    if (!fp) {
        return 0L;
    }
    fseek(fp, -64L, 2);
    fread(buf, 1, 64, fp);
    fclose(fp);

    for (i = 0, p = tag; i < 64 && *p != '\0'; i++) {
        if (buf[i] == *p) {
            p++;
        } else {
            p = tag;
        }
    }
    if (*p != '\0') {
        return 0L;
    }
    p = buf + i;
    q = verstr;
    while (*p != '\0' && *p != ']') {
        *q = *p;
        q++;
        p++;
    }
    *q = '\0';
    return *(long *)(p + 3);
}

/* Supply the next compressed input byte to the decoder. */
int read_decomp_byte(void)
{
    return getc(decomp_fp);
}

/* Expand an installer source file into its destination. */
int decompress_file(char *src, char *dst)
{
    char *buf;
    FILE *outfp;
    int nread;
    int nwritten;
    struct stat st;

    if (sameas(src, dst)) {
        sprintf(linebuf, "Can't decompress %s to itself!", src);
        error_msg(linebuf);
    }
    decomp_fp = fopen(src, "rb");
    if (!decomp_fp) {
        sprintf(linebuf, "Can't decompress from %s!", src);
        error_msg(linebuf);
        return 0;
    }
    if (fstat(fileno(decomp_fp), &st)) {
        sprintf(linebuf, "Can't get info on %s!", src);
        error_msg(linebuf);
        fclose(decomp_fp);
        return 0;
    }
    outfp = fopen(dst, "wb");
    if (!outfp) {
        sprintf(linebuf, "Can't decompress to %s!", dst);
        error_msg(linebuf);
        fclose(decomp_fp);
        return 0;
    }
    nread = init_decomp(read_decomp_byte);
    if (nread < 0) {
        sprintf(linebuf, "%s is not a compressed file.", src);
        error_msg(linebuf);
        fclose(decomp_fp);
        fclose(outfp);
        return 0;
    } else if (nread > 0) {
        error_msg("Not enough memory to decompress files.");
        fclose(decomp_fp);
        fclose(outfp);
        return 0;
    }
    buf = alcmem(32767);
    do {
        nread = read_decomp((unsigned char *)buf, 32767);
        if (nread > 0) {
            nwritten = fwrite(buf, 1, nread, outfp);
            if (nwritten < nread) {
                sprintf(linebuf, "Can't write to %s!", dst);
                error_msg(linebuf);
                fclose(decomp_fp);
                fclose(outfp);
                free(buf);
                free_decomp_tables();
                return 0;
            }
        }
    } while (nread == 32767);
    free(buf);
    free_decomp_tables();
    fclose(decomp_fp);
    fclose(outfp);
    setdtd(dst, file_time, file_date);
    fprintf(logfp, "\tdecompressed %s to %s\n", src, dst);
    return 1;
}

/* Merge a module definition while retaining site-specific settings. */
int merge_mdf_file(char *src, char *dst)
{
    FILE *infp;
    FILE *outfp;
    char modline[256];

    if (sameas(src, dst)) {
        sprintf(linebuf, "Can't merge %s into itself!", src);
        error_msg(linebuf);
    }
    outfp = fopen(dst, "rt");
    if (!outfp) {
        return copy_file(src, dst, 1);
    }
    modline[0] = '\0';
    while (fgets(modline, 256, outfp)) {
        if (sameto("Module Name:", modline)) {
            break;
        }
    }
    fclose(outfp);
    if (modline[0] == '\0') {
        sprintf(linebuf, "%s is not a MDF file!\n", dst);
        error_msg(linebuf);
        return 0;
    }
    outfp = fopen(dst, "wt");
    if (!outfp) {
        sprintf(linebuf, "Can't merge to %s!", dst);
        error_msg(linebuf);
        return 0;
    }
    infp = fopen(src, "rt");
    if (!infp) {
        sprintf(linebuf, "Can't merge from %s!", src);
        error_msg(linebuf);
        return 0;
    }
    while (fgets(linebuf, 512, infp)) {
        if (sameto("Module Name:", linebuf)) {
            fputs(modline, outfp);
        } else {
            fputs(linebuf, outfp);
        }
    }
    fprintf(logfp, "\tmerged %s into %s\n", src, dst);
    fclose(infp);
    fclose(outfp);
    return 1;
}

/* Run the message compiler for a merged catalog. */
int recompile_msg(char *fname)
{
    setcnf("LEVEL6", "");
    applyem(fname);
    fprintf(logfp, "\tasked system to recompile message file %s\n", fname);
    return 1;
}

/* Merge an installed message catalog with the distributed catalog. */
int merge_msg_file(char *src, char *dst)
{
    char tmpname[14];

    if (sameas(src, dst)) {
        sprintf(linebuf, "Can't merge %s into itself!", src);
        error_msg(linebuf);
    }
    tmpnam(tmpname);
    if (scan_old_msg(dst) < 0) {
        return 0;
    }
    if (!merge_msg_work(src, tmpname, dst)) {
        return 0;
    }
    if (!copy_file(tmpname, dst, -1)) {
        return 0;
    }
    unlink(src);
    unlink(tmpname);
    if (!recompile_msg(dst)) {
        return 0;
    }
    return 1;
}

/* Show a text file in the installer's built-in viewer. */
int view_file(char *fname, char *title)
{
    char *saved;
    long *offsets;
    int top = 0;
    int max_lines = 2048;
    int max_seen = 0;
    int done = 0;
    char *p;
    int row;
    int col;
    FILE *fp;

    fp = fopen(fname, "rt");
    if (!fp) {
        sprintf(linebuf, "Can't find file %s!", fname);
        error_msg(linebuf);
        return 0;
    }
    offsets = (long *)alczer(8192);
    saved = alcmem(4000);
    movmem(frzseg(), saved, 4000);
    explode(scn_view, 0, 0, 79, 24);
    cursiz(NOCURS);
    ansion(1);
    sstatr(63);
    prat(1, 0, "%s", title);

    do {
        fseek(fp, offsets[top], 0);
        sstatr(30);
        for (row = 0; row < 23; row++) {
            if (top + row > 0 && offsets[top + row] == 0L) {
                offsets[top + row] = ftell(fp);
            }
            max_seen = (top + row > max_seen) ? (top + row) : max_seen;
            if (!fgets(linebuf, 512, fp)) {
                max_lines = top + row;
                break;
            }
            col = 0;
            for (p = linebuf; *p != '\0'; p++) {
                if (*p == '\t') {
                    while (tmp1[col] = ' ', ++col % 8)
                        ;
                } else if (*p == '\n') {
                    break;
                } else {
                    tmp1[col++] = *p;
                }
            }
            while (col < 78) {
                tmp1[col++] = ' ';
            }
            prat(1, row + 1, "%-78.78s", tmp1);
        }
        if (row < 23) {
            sstatr(27);
            prat(1, row + 1, "%-78.78s", "                               (END OF FILE)");
        }
        sstatr(23);
        while (++row < 23) {
            prat(1, row + 1, "%-78.78s", "");
        }
        switch (getchc()) {
        case HOME:
            top = 0;
            break;
        case PGUP:
            top = (top - 22 < 0) ? 0 : top - 22;
            break;
        case CRSRUP:
            top = (top - 1 < 0) ? 0 : top - 1;
            break;
        case CRSRDN:
            top = (max_lines - 22 < top + 1) ? max_lines - 22 : top + 1;
            break;
        case PGDN:
            top = (max_lines - 22 < top + 22) ? max_lines - 22 : top + 22;
            break;
        case END:
            if (max_seen < max_lines) {
                fseek(fp, offsets[max_seen], 0);
            }
            for (row = max_seen; row < max_lines; row++) {
                offsets[row] = ftell(fp);
                if (!fgets(linebuf, 512, fp)) {
                    max_lines = row;
                }
            }
            top = max_lines - 22;
            break;
        case ESC:
            done = 1;
            break;
        }
    } while (!done);

    ansion(0);
    movmem(saved, frzseg(), 4000);
    free(saved);
    free(offsets);
    fclose(fp);
    return 1;
}

/* Queue keystrokes for an installer subprocess. */
void stuff_kbd(char *s)
{
    unsigned int buf_start;
    unsigned int buf_end;
    unsigned int tail;

    buf_start = peek(0x40, 0x80);
    buf_end = peek(0x40, 0x82);
    tail = peek(0x40, 0x1c);
    while (*s) {
        pokeb(64, tail++, *s++);
        pokeb(64, tail++, 0);
        if (tail >= buf_end) {
            tail = buf_start;
        }
    }
    poke(0x40, 0x1c, tail);
}

/* Validate a path supplied to the installer. */
int val_path(int c, char *s)
{
    c = toupper(c);
    if (*s == '\0' || isspace(*s)) {
        if (isalpha(c)) {
            stuff_kbd(":");
            return 1;
        } else {
            return 0;
        }
    }
    if (c == ':' && s[1] == ':') {
        return 0;
    }
#ifdef ANXINST_108
    if (isspace(c) || !isprint(c)) {
#else
    if (isspace(c) || c < ' ' || c > '~') {
#endif
        return 0;
    }
    return 1;
}

/* Initialize the installer source directory. */
int init_src_dir(char *argv0)
{
    int i;

    if (flags & FLG_SRCDIR) {
        return 1;
    }
    stzcpy(src_dir, argv0, 128);
    for (i = strlen(src_dir) - 1; i != 0; i--) {
        if (src_dir[i] == '\\') {
            break;
        }
    }
    src_dir[i] = '\0';
    return 1;
}

/* Get the directory containing the package files. */
int step_src_dir(void)
{
    struct fndblk fb;
    int len;

    if (prev_step > step && (flags & FLG_SRCDIR)) {
        return -1;
    }
    if (!(flags & FLG_SRCDIR)) {
        explodeto(scn_pop, 0, 0, 45, 6, 20, 15);
        strupr(src_dir);
        len = edtval(22, 20, 43, src_dir, val_path, ALLCAPS);
        if (!len) {
            return -1;
        }
    }
    strupr(src_dir);
    if (!isalpha(src_dir[0]) || src_dir[1] != ':') {
        error_msg("You must specify a drive letter.");
        flags &= ~FLG_SRCDIR;
        return 0;
    }
    len = strlen(src_dir);
    if (src_dir[len - 1] == '\\') {
        src_dir[--len] = '\0';
    }
    if (src_dir[len - 1] != ':') {
        if (!fnd1st(&fb, src_dir, 0x10)) {
            error_msg("Directory not found.");
            flags &= ~FLG_SRCDIR;
            return 0;
        }
    }
    sprintf(ini_path, "%s\\%s", src_dir, "ANXINST.INI");
    if (!fnd1st(&fb, ini_path, 0)) {
        error_msg("No ANXINST.INI found in that directory.");
        flags &= ~FLG_SRCDIR;
        return 0;
    }
    if (read_ini(ini_path, "[General]", "Background=", linebuf, 256)) {
        sprintf(tmp1, "%s\\%s", src_dir, linebuf);
        iniscn(tmp1, scn_bg);
    }
    if (read_ini(ini_path, "[General]", "DateStamp=", linebuf, 256)) {
        file_date = dcdate(linebuf);
    }
    if (file_date == -1) {
        file_date = today();
    }
    if (read_ini(ini_path, "[General]", "TimeStamp=", linebuf, 256)) {
        file_time = dctime(linebuf);
    }
    if (file_time == -1) {
        file_time = now();
    }
    if (read_ini(ini_path, "[General]", "TargetVersion=", linebuf, 256)) {
        strcpy(target_name, linebuf);
        flags |= FLG_VERSET;
        ver_mode = -1;
    }
    return 1;
}

/* Search for an existing BBS installation. */
int step_search_bbs(void)
{
    static int searched = 0;
    char *env;
    struct fndblk fb;
    int drv;

    if (searched++) {
        return 1;
    }
    if (flags & FLG_DSTDIR) {
        searched = 1;
        return 1;
    }
    if (flags & FLG_NOSEARCH) {
        stzcpy(dst_dir, "C:\\WGSERV", 128);
        searched = 1;
        return 1;
    }
    env = getenv("MBBS");
    if (env) {
        stzcpy(dst_dir, env, 128);
        return 1;
    }
    getcwd(dst_dir, 128);
    drv = strlen(dst_dir);
    if (dst_dir[drv - 1] == '\\') {
        dst_dir[--drv] = '\0';
    }
    if (!sameas(dst_dir, src_dir)) {
        return 1;
    }
    explodeto(scn_pop, 46, 0, 67, 2, 25, 7);
    for (drv = 3; drv <= 26; drv++) {
        if (kbhit()) {
            if (getch() == 27) {
                break;
            }
        }
        sstatr(47);
        prat(13, 1, "%c", drv + '@');
        if (getcurdir(drv, linebuf)) {
            continue;
        }
        sprintf(tmp1, "%c:\\%s%smajorbbs.exe", drv + '@', linebuf, linebuf[0] ? "\\" : "");
        if (fnd1st(&fb, tmp1, 0)) {
            sprintf(dst_dir, "%c:\\%s", drv + '@', linebuf);
            return 1;
        }
        sprintf(dst_dir, "%c:\\WGSERV", drv + '@');
        if (fnd1st(&fb, dst_dir, 0x10)) {
            return 1;
        }
        sprintf(dst_dir, "%c:\\BBSV6", drv + '@');
        if (fnd1st(&fb, dst_dir, 0x10)) {
            return 1;
        }
    }
    stzcpy(dst_dir, "C:\\WGSERV", 128);
    return 1;
}

/* Get the destination directory for the install. */
int step_dst_dir(void)
{
    struct fndblk fb;
    int len;

    if (prev_step > step && (flags & FLG_DSTDIR)) {
        step = 1;
        return 0;
    }
    if (!(flags & FLG_DSTDIR)) {
        explodeto(scn_pop, 0, 7, 45, 15, 10, 14);
        strupr(dst_dir);
        len = edtval(12, 21, 43, dst_dir, val_path, ALLCAPS);
        if (!len) {
            step = 1;
            return 0;
        }
    }
    strupr(dst_dir);
    if (!isalpha(dst_dir[0]) || dst_dir[1] != ':') {
        error_msg("You must specify a drive letter.");
        flags &= ~FLG_DSTDIR;
        return 0;
    }
    len = strlen(dst_dir);
    if (dst_dir[len - 1] == '\\') {
        dst_dir[len - 1] = '\0';
    }
    if (!fnd1st(&fb, dst_dir, 0x10)) {
        error_msg("Directory not found.");
        flags &= ~FLG_DSTDIR;
        return 0;
    }
    sprintf(linebuf, "%s\\%s", dst_dir, "MAJORBBS.EXE");
#ifdef ANXINST_108
    sprintf(tmp1, "%s\\%s", dst_dir, "WGSERVER.EXE");
    if (!fnd1st(&fb, linebuf, 0) && !fnd1st(&fb, tmp1, 0)) {
#else
    if (!fnd1st(&fb, linebuf, 0)) {
#endif
        error_msg("MajorBBS or Worldgroup not found there.");
        flags &= ~FLG_DSTDIR;
        return 0;
    }
    sprintf(batfile, "%s\\%s", dst_dir, "ANXINSTB.BAT");
    unlink(batfile);
    append_bat("@ECHO OFF");
    return 1;
}

/* Check available disk space before copying files. */
int step_disk_space(void)
{
    long needed;
    long avail;

    if (!read_ini(ini_path, "[General]", "DiskNeeded=", linebuf, 256)) {
        error_msg("Can't get disk space requirements.");
        return 1;
    }
    needed = atol(linebuf);
    avail = dskfre(dst_dir[0] - '@') / 1024L;
    if (avail < needed) {
        explodeto(scn_pop, 46, 6, 79, 11, 25, 7);
        sstatr(79);
        prat(11, 2, "%c", dst_dir[0]);
        prat(24, 3, "%sKB", l2as(needed));
        prat(25, 4, "%sKB", l2as(avail));
        getch();
        return 0;
    }
    return 1;
}

/* Check the version of the installed BBS. */
int step_version(void)
{
    char choices[2][40] = {
        "MajorBBS 6.21 to 6.25",
        "Worldgroup 1.00 to 2.00"
    };
    char *chcs[3];
    struct fndblk fb;
    int sel;

    if (flags & FLG_VERSET) {
        return (prev_step > step) ? 0 : 1;
    }
    sprintf(linebuf, "%s\\BBSMENU.DAT", dst_dir);
    if (fnd1st(&fb, linebuf, 0)) {
        ver_mode = 1;
    } else {
        ver_mode = 0;
    }
    explodeto(scn_prog, 35, 0, 71, 9, 25, 7);
    selatr = 95;
    nslatr = 23;
    chcs[0] = choices[0];
    chcs[1] = choices[1];
    chcs[2] = NULL;
    sel = choowd(chcs, ver_mode, 2, 4, 34, 5, 1);
    if (sel < 0) {
        return 0;
    }
    strcpy(target_name, choices[sel]);
    ver_mode = sel;
    return 1;
}

/* Ask whether the existing installation should be backed up. */
int step_ask_backup(void)
{
    int rc;

    if (flags & (FLG_NOBACK | FLG_BAKDIR)) {
        return (prev_step > step) ? 0 : 1;
    }
    strcpy(linebuf, "Yes");
    explodeto(scn_prog, 0, 0, 34, 9, 13, 2);
    rc = edtval(43, 10, 4, linebuf, validyn, MCHOICE);
    if (!rc) {
        return 0;
    }
    do_backup = (toupper(linebuf[0]) == 'Y') ? 1 : 0;
    return 1;
}

/* Get the backup directory for an existing installation. */
int step_bak_dir(void)
{
    int len;
    int first = 0;

    if (prev_step > step && (flags & FLG_BAKDIR)) {
        step = 6;
        return 0;
    }
    if (!first++) {
        if (flags & FLG_BAKDIR) {
            stzcpy(linebuf, bak_dir, 128);
            sprintf(bak_dir, "%s\\%s", dst_dir, linebuf);
        } else {
            sprintf(bak_dir, "%s\\ANXINST.BAK", dst_dir);
        }
    }
    if (!(flags & FLG_BAKDIR)) {
        explodeto(scn_prog, 0, 10, 45, 18, 20, 13);
        strupr(bak_dir);
        len = edtval(22, 20, 43, bak_dir, val_path, ALLCAPS);
        if (!len) {
            step = 6;
            return 0;
        }
    }
    strupr(bak_dir);
    if (!isalpha(bak_dir[0]) || bak_dir[1] != ':') {
        error_msg("You must specify a drive letter.");
        flags &= ~FLG_BAKDIR;
        return 0;
    }
    len = strlen(bak_dir);
    if (bak_dir[len - 1] == '\\') {
        bak_dir[len - 1] = '\0';
    }
    if (!dskfre(bak_dir[0] - '@')) {
        error_msg("Drive not available for backup.");
        flags &= ~FLG_BAKDIR;
        return 0;
    }
    return 1;
}

/* Show the proposed installation and wait for confirmation. */
int step_confirm(void)
{
    char choices[3][40] = {
        "    Install using these settings    ",
        "  Go back and change your settings  ",
        "      Exit without installing       "
    };
    char *chcs[3];
    int i;

    explodeto(scn_conf, 0, 0, 45, 22, 20, 1);
    sstatr(26);
    prat(2, 4, "%-42.42s", src_dir);
    if (read_ini(ini_path, "[General]", "Product=", linebuf, 256)) {
        read_ini(ini_path, "[General]", "Version=", tmp1, 256);
        sstatr(31);
        prat(2, 5, "%-36.36s %5.5s", linebuf, tmp1);
    }
    sstatr(26);
    prat(2, 8, "%-42.42s", dst_dir);
    prat(15, 10, "%29.29s", target_name);
    if (do_backup) {
        prat(41, 12, "YES");
        prat(2, 15, "%-42.42s", bak_dir);
    } else {
        prat(41, 12, "NO");
        prat(2, 14, "%42.42s", "");
    }
    selatr = 95;
    nslatr = 23;
    for (i = 0; i < 3; i++) {
        chcs[i] = choices[i];
    }
    i = choose(3, chcs, 5, 18, 40, 20, 1);
    switch (i) {
    case 0:
        return 1;
    case 1:
        step = 1;
        return 0;
    case 2:
        return -1;
    default:
        step = do_backup ? 7 : 6;
    }
    return 0;
}

/* Create the destination directories required by the package. */
int step_make_dirs(void)
{
    int i;

    show_progress("Creating subdirectories...", 0, 1);
    if (read_ini(ini_path, "[DestDirs]", "NumDirs=", linebuf, 256)) {
        num_dirs = (int)atol(linebuf) + 1;
    } else {
        num_dirs = 1;
    }
    dest_dirs = (char (*)[64])alczer(num_dirs * 64);
    for (i = 1; i < num_dirs; i++) {
        show_progress(NULL, i, num_dirs);
        sprintf(linebuf, "%d=", i);
        read_ini(ini_path, "[DestDirs]", linebuf, dest_dirs[i], 64);
        sprintf(tmp1, "%s%s", dst_dir, dest_dirs[i]);
        if (!make_dir_tree(tmp1)) {
            return -1;
        }
    }
    show_progress(NULL, 1, 1);
    return 1;
}

/* Back up files before the installer replaces them. */
int step_backup(void)
{
    char key[6];
    char *tok;
    int dir_idx;
    int i;
    int count;

    show_progress("Backing up existing files...", 0, 1);
    if (!read_ini(ini_path, "[Backup]", "Files=", linebuf, 256)) {
        error_msg("Can't get list of files to back up.");
        return -1;
    }
    count = (int)atol(linebuf);
    for (i = 1; i <= count; i++) {
        show_progress(NULL, i, count);
        sprintf(key, "%d=", i);
        read_ini(ini_path, "[Backup]", key, linebuf, 512);
        tok = strtok(linebuf, " \t\r\n");
        dir_idx = (int)atol(tok);
        tok = strtok(NULL, " \t\r\n");
        sprintf(tmp1, "%s%s\\%s", dst_dir, dest_dirs[dir_idx], tok);
        sprintf(tmp2, "%s\\%s", bak_dir, tok);
        if (!copy_file(tmp1, tmp2, 0)) {
            return -1;
        }
    }
    return 1;
}

/* Copy the package files into the destination. */
int step_copy(void)
{
    int i;
    int always_count = 0;
    char key[6];
    int ver_count = 0;
    int total = 0;
    int is_comp;
    int overwrite;
    long old_ver;
    long new_ver;
    char *src_name;
    char *dst_name;
    int dir_idx;
    char tmp_path[80];
    char old_verstr[16];
    struct fndblk fb;

    show_progress("Copying new files...", 0, 1);
    if (read_ini(ini_path, "[Always]", "Files=", linebuf, 256)) {
        always_count = (int)atol(linebuf);
    }
    if (read_ini(ini_path, ver_mode ? "[Worldgroup Only]" : "[6.2x Only]", "Files=", linebuf, 256)) {
        ver_count = (int)atol(linebuf);
    }
    total = always_count + ver_count;
    for (i = 1; i <= total; i++) {
        show_progress(NULL, i, total);
        if (i <= always_count) {
            sprintf(key, "%d=", i);
            dir_idx = read_ini(ini_path, "[Always]", key, linebuf, 512);
        } else {
            sprintf(key, "%d=", i - always_count);
            dir_idx = read_ini(ini_path, ver_mode ? "[Worldgroup Only]" : "[6.2x Only]", key, linebuf, 512);
        }
        if (!dir_idx) {
            continue;
        }
        src_name = strtok(linebuf, " \t\r\n");
        dir_idx = (int)atol(src_name);
        src_name = strtok(NULL, " \t\r\n");
        overwrite = (toupper(*src_name) == 'Y') ? 1 : 0;
        src_name = strtok(NULL, " \t\r\n");
        is_comp = (toupper(*src_name) == 'C') ? 1 : 0;
        src_name = strtok(NULL, " \t\r\n");
        if (!src_name) {
            sprintf(linebuf, "Error copying file #%d", i);
            error_msg(linebuf);
            return -1;
        }
        dst_name = strtok(NULL, " \t\r\n");
        if (!dst_name) {
            dst_name = src_name;
        }
        sprintf(tmp1, "%s\\%s", src_dir, src_name);
        sprintf(tmp2, "%s%s\\%s", dst_dir, dest_dirs[dir_idx], dst_name);
        if (!overwrite && fnd1st(&fb, tmp2, 0)) {
            fprintf(logfp, "\tskipping %s (already exists)\n", tmp2);
            continue;
        }
        old_ver = -1L;
        if (samend(tmp2, ".DLL") && !(flags & FLG_NOVER)) {
            old_ver = get_dll_ver(tmp2, old_verstr);
        }
        if (old_ver > 0L) {
            stzcpy(tmp_path, tmp2, 80);
            strcpy(tmp_path + strlen(tmp_path) - 4, ".TMP");
            unlink(tmp_path);
            rename(tmp2, tmp_path);
            fprintf(logfp, "\trenamed %s to %s\n", tmp2, tmp_path);
        }
        if (is_comp) {
            if (!decompress_file(tmp1, tmp2)) {
                return -1;
            }
        } else {
            if (!copy_file(tmp1, tmp2, 1)) {
                return -1;
            }
        }
        new_ver = get_dll_ver(tmp2, linebuf);
        if (old_ver <= 0L) {
            continue;
        }
        if (new_ver >= old_ver) {
            fprintf(logfp, "\t\t(updated it from version %s to %s)\n", old_verstr, linebuf);
            unlink(tmp_path);
            fprintf(logfp, "\tdeleted %s\n", tmp_path);
            continue;
        }
        fprintf(logfp, "\t\t(existing DLL was newer (%s > %s) so restoring it)\n", old_verstr, linebuf);
        unlink(tmp2);
        fprintf(logfp, "\tdeleted %s\n", tmp2);
        rename(tmp_path, tmp2);
#ifdef ANXINST_108
        fprintf(logfp, "\trenamed %s to %s\n", tmp_path, tmp2);
#else
        fprintf(logfp, "renamed %s to %s\n", tmp_path, tmp2);
#endif
    }
    return 1;
}

/* Merge the installed module definition with the package version. */
int step_merge_mdf(void)
{
    int i;
    int count;
    char key[6];
    char *src_name;
    char *dst_name;
    int dir_idx;

    show_progress("Merging MDF files...", 0, 1);
    if (!read_ini(ini_path, "[MergeMDF]", "Files=", linebuf, 256)) {
        return 1;
    }
    count = (int)atol(linebuf);
    for (i = 1; i <= count; i++) {
        show_progress(NULL, i, count);
        sprintf(key, "%d=", i);
        read_ini(ini_path, "[MergeMDF]", key, linebuf, 512);
        src_name = strtok(linebuf, " \t\r\n");
        dir_idx = (int)atol(src_name);
        src_name = strtok(NULL, " \t\r\n");
        dst_name = strtok(NULL, " \t\r\n");
        if (!dst_name) {
            sprintf(linebuf, "Error merging MDF #%d", i);
            error_msg(linebuf);
            return -1;
        }
        sprintf(tmp1, "%s%s\\%s", dst_dir, dest_dirs[dir_idx], src_name);
        sprintf(tmp2, "%s%s\\%s", dst_dir, dest_dirs[dir_idx], dst_name);
        if (!merge_mdf_file(tmp1, tmp2)) {
            return -1;
        }
        unlink(tmp1);
    }
    return 1;
}

/* Merge and recompile updated message catalogs. */
int step_merge_msg(void)
{
    int i;
    int count;
    char key[6];
    char *src_name;
    char *dst_name;
    int dir_idx;

    show_progress("Merging MSG files...", 0, 1);
    if (!read_ini(ini_path, "[MergeMSG]", "Files=", linebuf, 256)) {
        return 1;
    }
    count = (int)atol(linebuf);
    for (i = 1; i <= count; i++) {
        show_progress(NULL, i, count);
        sprintf(key, "%d=", i);
        read_ini(ini_path, "[MergeMSG]", key, linebuf, 512);
        src_name = strtok(linebuf, " \t\r\n");
        dir_idx = (int)atol(src_name);
        src_name = strtok(NULL, " \t\r\n");
        dst_name = strtok(NULL, " \t\r\n");
        if (!dst_name) {
            sprintf(linebuf, "Error merging MSG #%d", i);
            error_msg(linebuf);
            return -1;
        }
        sprintf(tmp1, "%s%s\\%s", dst_dir, dest_dirs[dir_idx], src_name);
        sprintf(tmp2, "%s%s\\%s", dst_dir, dest_dirs[dir_idx], dst_name);
        if (!merge_msg_file(tmp1, tmp2)) {
            return -1;
        }
        unlink(tmp1);
    }
    return 1;
}

/* Handle adding the module to the system menu. */
int step_menuize(void)
{
    int rc;

    if (!read_ini(ini_path, "[General]", "Menuized=", linebuf, 256)) {
        return 1;
    }
    if (toupper(linebuf[0]) != 'Y') {
        return 1;
    }
    strcpy(linebuf, "Yes");
    explodeto(scn_pop, 0, 19, 37, 23, 20, 16);
    rc = edtval(53, 19, 4, linebuf, validyn, MCHOICE);
    if (!rc || toupper(linebuf[0]) != 'Y') {
        return 1;
    }
    append_bat("BTRIEVE >NUL /P:2048 /F:10 /M:64 /E");
    append_bat("BBSMTREE");
    append_bat("BBSRMB");
    return 1;
}

/* Offer to display the release notes. */
int step_relnotes(void)
{
    char key[6];
    int count;
    char *tok;
    int dir_idx;
    char title[80];
    int i;

    if (!read_ini(ini_path, "[Release Notes]", "Files=", linebuf, 256)) {
        return 1;
    }
    count = (int)atol(linebuf);
    for (i = 1; i <= count; i++) {
        sprintf(key, "%d=", i);
        read_ini(ini_path, "[Release Notes]", key, linebuf, 512);
        tok = strtok(linebuf, " \t\r\n");
        dir_idx = (int)atol(tok);
        tok = strtok(NULL, " \t\r\n");
        sprintf(tmp1, "%s%s\\%s", dst_dir, dest_dirs[dir_idx], tok);
        if (read_ini(ini_path, "[General]", "Product=", linebuf, 256)) {
            read_ini(ini_path, "[General]", "Version=", linebuf + 256, 256);
            sprintf(title, "Release notes for %s %s:", linebuf, linebuf + 256);
        }
        if (!view_file(tmp1, title)) {
            return -1;
        }
    }
    return 1;
}

/* Check the serial number entered in the installer. */
int val_serial(int c)
{
    c = toupper(c);
    if (c == 'O' || c == '0') {
        return 0;
    }
    if (c == '1') {
        stuff_kbd("I");
        return 0;
    }
    if (c == '2') {
        stuff_kbd("Z");
        return 0;
    }
    if (isalnum(c)) {
        return 1;
    }
    return 0;
}

/* Prompt for the installer serial number and retain the accepted text. */
int edit_serial(char *fname, char *optname, char *prompt)
{
    char serial[10];
    FILE *fp;
    long pos;
    char *p;
    int i;
    int found = 0;

    fp = fopen(fname, "r+");
    if (!fp) {
        sprintf(linebuf, "Can't find file %s!", fname);
        error_msg(linebuf);
        return -1;
    }
    fseek(fp, 0L, 0);
    while (!found) {
        pos = ftell(fp);
        if (!fgets(linebuf, 512, fp)) {
            break;
        }
        if (sameto(optname, linebuf)) {
            found = 1;
        }
    }
    if (!found) {
        sprintf(linebuf, "MSG %s not found in %s!", optname, fname);
        error_msg(linebuf);
        fclose(fp);
        return -1;
    }
    for (p = linebuf; *p != '\0' && *p != '{'; p++) {
    }
    p++;
    for (i = 0; i < 9 && p[i] != '}'; i++) {
        serial[i] = p[i];
    }
    serial[i] = '\0';

    explodeto(scn_prog, 46, 10, 78, 23, 24, 6);
    sstatr(26);
    prat(16 - strlen(prompt) / 2, 2, "%s", prompt);
    i = edtval(36, 12, 10, serial, val_serial, ALLCAPS);
    if (!i || serial[0] == '\0' || isspace(serial[0])) {
        return 1;
    }
    if (strlen(serial) < 9) {
        error_msg("Serial number must be 9 letters long!");
        return 0;
    }
    fprintf(logfp, "Put serial number %s in option %s, file %s\n", serial, optname, fname);
    for (i = 0; i < 9; i++) {
        p[i] = serial[i];
    }
    p[i] = '}';
    fseek(fp, pos, 0);
    fputs(linebuf, fp);
    fclose(fp);
    if (!recompile_msg(fname)) {
        return 0;
    }
    return 1;
}

/* Handle the serial-number prompt. */
int step_serial(void)
{
    char *optname;
    char *prompt;
    char key[6];
    int count;
    char *tok;
    int dir_idx;
    char inibuf[80];
    char fname[80];
    int i;

    if (!read_ini(ini_path, "[Serial Number]", "Files=", linebuf, 256)) {
        return 1;
    }
    count = (int)atol(linebuf);
    for (i = 1; i <= count; i++) {
        sprintf(key, "%d=", i);
        read_ini(ini_path, "[Serial Number]", key, inibuf, 256);
        tok = strtok(inibuf, " \t\r\n");
        dir_idx = (int)atol(tok);
        tok = strtok(NULL, " \t\r\n");
        sprintf(fname, "%s%s\\%s", dst_dir, dest_dirs[dir_idx], tok);
        optname = strtok(NULL, " \t\r\n");
        prompt = strtok(NULL, "\r\n");
        if (!optname || !prompt) {
            continue;
        }
        edit_serial(fname, optname, prompt);
    }
    return 1;
}

#ifdef ANXINST_108
/* Run the package's post-install step. */
int step_post_install(void)
{
    char key[6];
    int count;
    char cmd[80];
    int i;

    if (!read_ini(ini_path, "[Post Install]", "Commands=", linebuf, 256)) {
        return 1;
    }
    count = (int)atol(linebuf);
    for (i = 1; i <= count; i++) {
        sprintf(key, "%d=", i);
        read_ini(ini_path, "[Post Install]", key, cmd, 256);
        append_bat(cmd);
    }
    return 1;
}
#endif

/* Load the installer screens used by the interactive steps. */
int load_screens(char *argv0)
{
    struct stat st;
    int rc;

    scn_bg = alcmem(4000);
    scn_pop = alcmem(4000);
    scn_prog = alcmem(4000);
    scn_conf = alcmem(4000);
    scn_view = alcmem(4000);

    strcpy(tmp1, argv0);
    strcpy(tmp1 + strlen(tmp1) - 3, "SCN");
    decomp_fp = fopen(tmp1, "rb");
    if (!decomp_fp) {
        fprintf(stderr, "ANXINST can't find the file ANXINST.SCN.  It needs this file\n");
        fprintf(stderr, "in its directory in order to function.\n");
        return 0;
    }
    if (fstat(fileno(decomp_fp), &st)) {
        fprintf(stderr, "ANXINST: fatal error - can't fstat() ANXINST.SCN.\n");
        return 0;
    }
    rc = init_decomp(read_decomp_byte);
    if (rc < 0) {
        fprintf(stderr, "ANXINST: fatal error - can't decompress ANXINST.SCN.\n");
        return 0;
    } else if (rc > 0) {
        fprintf(stderr, "ANXINST: not enough memory to run install.\n");
        return 0;
    }
    read_decomp((unsigned char *)scn_bg, 4000);
    read_decomp((unsigned char *)scn_pop, 4000);
    read_decomp((unsigned char *)scn_prog, 4000);
    read_decomp((unsigned char *)scn_conf, 4000);
    rc = read_decomp((unsigned char *)scn_view, 4000);
    if (rc < 4000) {
        fprintf(stderr, "ANXINST: fatal error decompressing ANXINST.SCN.\n");
        return 0;
    }
    free_decomp_tables();
    fclose(decomp_fp);
    return 1;
}

/* Dispatch the installer step selected by the current state. */
int do_step(char *argv0)
{
    int rc;

    switch (step) {
    case 0:
        init_src_dir(argv0);
        step++;
    case 1:
        rc = step_src_dir();
        if (rc <= 0) {
            return rc;
        }
        step++;
        return 0;
    case 2:
        step_search_bbs();
        step++;
        return 0;
    case 3:
        rc = step_dst_dir();
        if (rc <= 0) {
            return rc;
        }
        step++;
    case 4:
        if (!step_disk_space()) {
            step = 3;
            return 0;
        }
        step++;
        return 0;
    case 5:
        if (!step_version()) {
            step = 3;
            return 0;
        }
        step++;
        return 0;
    case 6:
        if (!step_ask_backup()) {
            step = 5;
            return 0;
        }
        step++;
    case 7:
        cursiz(LILCURS);
        if (do_backup) {
            rc = step_bak_dir();
            if (rc <= 0) {
                return rc;
            }
        }
        step++;
        return 0;
    case 8:
        rc = step_confirm();
        if (rc <= 0) {
            return rc;
        }
        step++;
        return 0;
    case 9:
        if (!logfp) {
            sprintf(log_path, "%s\\%s", dst_dir, "ANXINST.LOG");
            logfp = fopen(log_path, "at");
            if (!logfp) {
                error_msg("Can't open install logfile!");
                return -1;
            }
            fprintf(logfp, "\n\nANNEX INSTALLER " ANX_VERSION " LOGFILE, %s %s\n\n",
                    ncdate(today()), nctime(now()));
        }
        step++;
    case 10:
        cursiz(NOCURS);
        rc = step_make_dirs();
        if (rc <= 0) {
            return rc;
        }
        step++;
    case 11:
        if (do_backup) {
            show_progress("Making backup directory...", 0, 1);
            rc = make_dir_tree(bak_dir);
            show_progress(NULL, 1, 1);
            if (!rc) {
                step = 7;
                return 0;
            }
        }
        step++;
    case 12:
        if (do_backup) {
            rc = step_backup();
            if (rc <= 0) {
                return rc;
            }
        }
        step++;
    case 13:
        rc = step_copy();
        if (rc <= 0) {
            return rc;
        }
        step++;
    case 14:
        rc = step_merge_mdf();
        if (rc <= 0) {
            return rc;
        }
        step++;
    case 15:
        setdisk(dst_dir[0] - 'A');
        chdir(dst_dir);
        rc = step_merge_msg();
        if (rc <= 0) {
            return rc;
        }
        step++;
        fprintf(logfp, "Concluding install...\n");
        return 0;
    case 16:
        cursiz(LILCURS);
        rc = step_menuize();
        if (rc <= 0) {
            return rc;
        }
        step++;
        return 0;
    case 17:
        rc = step_serial();
        if (rc <= 0) {
            return rc;
        }
        step++;
        return 0;
    case 18:
        cursiz(NOCURS);
        rc = step_relnotes();
        if (rc <= 0) {
            return rc;
        }
        step++;
        return 0;
    case 19:
        unlink("BBSINT.REF");
        unlink("MDF.REF");
#ifdef ANXINST_108
        step_post_install();
#endif
        if (ver_mode) {
            append_bat("ECHO Type WG(Enter) to return to Worldgroup...");
        } else {
            append_bat("ECHO Type BBS(Enter) to return to MajorBBS...");
        }
        return 1;
    default:
        return -1;
    }
}

char help_text[] =
    "Annex Installer " ANX_VERSION "\n"
    "\t(C) 1996 Annex Online Services / Randall R. Spangler\n\n"
    "You can just type ANXINST by itself to run in full-interactive mode, or you\n"
    "can use any or all of the following command-line arguments:\n\n"
    "\t-Sdirectory\tSpecifies the source directory\n"
    "\t-NOSEARCH\tDisables automatically searching for your BBS's\n"
    "\t\t\tdirectory (use this if install hangs when searching)\n"
    "\t-Ddirectory\tSpecifies the destination (BBS) directory\n"
    "\t-WG\t\tForces the Worldgroup version to be installed\n"
    "\t-MBBS\t\tForces the MajorBBS 6.2x version to be installed\n"
    "\t-NOBACK\t\tDisables backing up existing files (not recommended)\n"
    "\t-Bdirectory\tSpecifies the subdir to back up BBS files into\n"
    "\t-NOVER\t\tDon't check if existing DLLs are newer versions\n"
    "\t-? or -H\tPrints this help\n";

/* Apply an installer command-line switch to the selected options. */
int parse_arg(char *arg)
{
    if (sameas(arg, "nosearch")) {
        flags |= FLG_NOSEARCH;
        return 0;
    }
    if (sameas(arg, "wg")) {
        ver_mode = 1;
        flags |= FLG_VERSET;
        return 0;
    }
    if (sameas(arg, "mbbs")) {
        ver_mode = 1;
        flags |= FLG_VERSET;
        return 0;
    }
    if (sameas(arg, "noback")) {
        do_backup = 0;
        flags |= FLG_NOBACK;
        return 0;
    }
    if (sameas(arg, "nover")) {
        flags |= FLG_NOVER;
        return 0;
    }
    switch (toupper(*arg)) {
    case 'D':
        stzcpy(dst_dir, arg + 1, 128);
        flags |= FLG_DSTDIR;
        return 0;
    case 'S':
        stzcpy(src_dir, arg + 1, 128);
        flags |= FLG_SRCDIR;
        return 0;
    case 'B':
        stzcpy(bak_dir, arg + 1, 128);
        flags |= FLG_BAKDIR;
        return 0;
    case '?':
    case 'H':
        fprintf(stderr, "%s", help_text);
        return -1;
    default:
        fprintf(stderr, "Unknown command-line argument %s\n");
        fprintf(stderr, "Type ANXINST -? for help\n");
        return -1;
    }
}

/* Parse installer options and run the interactive installation
 * sequence. */
int main(int argc, char *argv[])
{
    int i;
    int rc;
    char *p;
    int *vram;

    for (i = 1; i < argc; i++) {
        if (argv[i][0] != '-' && argv[i][0] != '/') {
            fprintf(stderr, "%s", help_text);
            return 1;
        }
        for (p = argv[i] + 1; *p != '\0'; p++) {
            rc = parse_arg(p);
            if (rc == 0) {
                break;
            } else if (rc < 0) {
                return 1;
            }
        }
    }

    setcrit();
    orig_scn = alcmem(4000);
    memcpy(orig_scn, frzseg(), 4000);

    if (!load_screens(argv[0])) {
        return 1;
    }

    explode(scn_bg, 0, 0, 79, 24);
    sstatr(11);
    prat(63, 6, "Version %s", ANX_VERSION);
    view_file("readme.1st", "Welcome to Annex Installer!  Before you install, please read this:");

    do {
        rc = step;
        i = do_step(argv[0]);
        prev_step = rc;
        movmem(scn_bg, frzseg(), 4000);
    } while (i == 0);

    memcpy(frzseg(), orig_scn, 4000);
    cursiz(LILCURS);
    if (logfp) {
        fprintf(logfp, "Memory free at end of install: %ld bytes\n", farcoreleft());
    }
    if (i < 0) {
        i = 1;
        if (logfp) {
            fprintf(logfp, "Install aborted.\n");
        }
        explodeto(scn_pop, 46, 3, 70, 5, 28, 14);
        if (batfile[0] != '\0') {
            unlink(batfile);
        }
    } else {
        i = 0;
        for (rc = 0, vram = (int *)frzseg(); rc < 4000; rc += 2) {
            *vram++ = 512;
        }
        fprintf(logfp, "Install successful!\n");
        explodeto(scn_pop, 46, 12, 73, 15, 28, 14);
        stuff_kbd("ANXINSTB.BAT\r");
    }
    fprintf(stderr, "\n");
    if (logfp) {
        fclose(logfp);
    }
    return i;
}
