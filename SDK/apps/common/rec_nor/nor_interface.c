#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".nor_interface.data.bss")
#pragma data_seg(".nor_interface.data")
#pragma const_seg(".nor_interface.text.const")
#pragma code_seg(".nor_interface.text")
#endif
#include "nor_interface.h"
#include "nor_rec_fs.h"

#define NO_DEBUG_EN

#ifdef NO_DEBUG_EN
#undef r_printf
#undef y_printf
#define r_printf(...)
#define y_printf(...)
#endif

#define NOR_FS_SECTOR_S     (4*1024L)
#define NOR_FS_S_SECTOR     (1)
#define NOR_FS_E_SECTOR     (NOR_FS_SECTOR_S-1)

extern bool ftype_compare(const char *types, const char *ext);

#define RECFILEHEAD  SDFILE_FILE_HEAD

struct nor_fs_rec {
    NOR_RECFILESYSTEM recfs;
    NOR_REC_FILE recfile;
    u32 nor_fs_index;
    int first_flag;
    int is_read_only;
};

static int rec_norflash_spirec_read(void *device, u8 *buf, u32 addr, u32 len)
{
    return dev_bulk_read(device, buf, addr, len);
}

static int rec_norflash_spirec_write(void *device, u8 *buf, u32 addr, u32 len)
{
    return dev_bulk_write(device, buf, addr, len);
}

static void rec_norflash_spirec_eraser(void *device, u32 addr)
{
    dev_ioctl(device, IOCTL_ERASE_SECTOR, addr);
}

static int rec_norflash_get_capacity(void *device)
{
    int capacity = 0;
    dev_ioctl(device, IOCTL_GET_CAPACITY, (u32)&capacity);
    return capacity;
}

static int rec_norflash_get_part_info(void *device, u32 *s_addr, u32 *size)
{
    u32 buf[2] = {0};
    buf[0] = (u32)s_addr;
    buf[1] = (u32)size;
    int reg = dev_ioctl(device, IOCTL_GET_PART_INFO, (u32)buf);
    if (reg) {
        log_e("get part info err!!!!!!!!");
    }
    return reg;
}

static int get_filename_by_path(char *filename, char *path)
{
    int len = strlen(path);
    char *name = (char *)path;
    name = path + len;
    for (int i = len; i >= 0; i--) {
        if (*name-- == '/') {
            break;
        }
        if ((len - i) > 15) {
            r_printf(">>>[test]:i= %d,len = %d\n", i, len);
            log_w("filename is too long!!!!!!!!");
            break;
        }
    }

    memcpy(filename, name + 2, 15);
    filename[15] = 0;
    return 1;
}

static void nor_rec_set_priv_info(FILE *_file, u8 *info)
{
    struct imount *mt = _file->mt;
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;
    memcpy(&private_data->recfile.priv_data, info, strlen((const char *)info));
}

static int nor_rec_get_priv_info(FILE *_file, u8 *info, int len)
{
    if (len > 16) {
        len = 16;
    }
    struct imount *mt = _file->mt;
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;
    memcpy(info, &private_data->recfile.priv_data, len);
    return len;
}

static int get_ext_name(char *path, char *ext)
{
    int len = strlen(path);
    char *name = (char *)path;
    while (len--) {
        if (*name++ == '.') {
            break;
        }
    }
    if (len <= 0) {
        name = path + (strlen(path) - 3);
    }
    memcpy(ext, name, 3);
    ext[3] = 0;
    return 1;
}

static void add_path_index(const char *path, u32 index)
{
    int last_num = -1;
    char *file_num_str;

    last_num = index ;
    file_num_str = strrchr(path, '.') - 4;
    if (last_num > 9999) {
        last_num = 0;
    }
    file_num_str[0] = last_num / 1000 + '0';
    file_num_str[1] = last_num % 1000 / 100 + '0';
    file_num_str[2] = last_num % 100 / 10 + '0';
    file_num_str[3] = last_num % 10 + '0';
}

static u32 recfs_init(struct __NOR_RECFILESYSTEM *recfs)
{
    recfs->eraser = rec_norflash_spirec_eraser;
    recfs->read   = rec_norflash_spirec_read;
    recfs->write  = rec_norflash_spirec_write;

    return true;
}

static int nor_fs_mount(struct imount *mt, int cache_num)
{
    int part_capacity = 0;
    y_printf("\n >>>[test]:func = %s,line= %d\n", __FUNCTION__, __LINE__);
    struct nor_fs_rec *rec_fs_file = zalloc(sizeof(struct nor_fs_rec));
    struct vfs_partition *app_part = &mt->part;
    app_part->private_data = rec_fs_file;
    rec_fs_file->recfs.device = mt->dev.fd;
    rec_fs_file->is_read_only = 0;

    part_capacity = rec_norflash_get_capacity(rec_fs_file->recfs.device);
    r_printf(">>>[test]:capacity = 0x%x\n", part_capacity);

    recfs_init(&rec_fs_file->recfs);
    nor_pfs_init(&rec_fs_file->recfs, NOR_FS_S_SECTOR, part_capacity / NOR_FS_E_SECTOR, 12);
    rec_pfs_scan(&rec_fs_file->recfs);
    rec_fs_file->nor_fs_index = rec_fs_file->recfs.index.index;

    app_part->offset = 0;
    app_part->dir[0] = 'C';
    app_part->dir[1] = '\0';

    return 0;
}

static int nor_fs_open(FILE *_file, const char *path, const char *mode)
{
    int index;
    /* int reg; */
    char filename[16] = {0};
    y_printf("\n>>>[test]:nor_fs_open\n");
    struct imount *mt = _file->mt;
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;
    if (mode[0] == 'w') {
        y_printf(">>>[test]:goto create\n");
        char ext[4] = {0};
        get_ext_name((char *)path, (char *)ext);
        if (memcmp(ext, "WAV", 3) == 0 || memcmp(ext, "wav", 3) == 0) {
            private_data->first_flag = 1;
        } else {
            private_data->first_flag = 0;
        }

        index = create_nor_recfile(&private_data->recfs, &private_data->recfile);
        private_data->nor_fs_index = index;
        r_printf(">>>[test]: create_recfile index= %d\n", index);
        add_path_index(path, index);
        printf(">>>[test]: create_recfile path= %s\n", path);
    } else if (mode[0] == 'r') {
        y_printf(">>>[test]: nor_fs_open private_data->index= %d\n", private_data->nor_fs_index);
        if (private_data->nor_fs_index) {
            index = private_data->nor_fs_index;
        } else {
            log_e("error!!!!!!!!!");
            private_data->nor_fs_index = 0;
            return 1;
        }
        add_path_index(path, index);
        printf(">>>[test]: nor_fs_open read path= %s\n", path);
        open_nor_recfile(index, &private_data->recfs, &private_data->recfile);
        private_data->is_read_only = 1;
    }
    get_filename_by_path((char *)filename, (char *) path);
    nor_rec_set_priv_info(_file, (u8 *)filename);

    return 0;
}

static int nor_fs_write(FILE *_file, void *buff, u32 len)
{
    u16 w_len;
    struct imount *mt = _file->mt;
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;
    if (private_data->first_flag == 1) {
        memset(buff, 0xff, 90);
        private_data->first_flag = 0;
    }
    w_len = recfile_write(&private_data->recfile, buff, len);
    return w_len;
}

static int nor_fs_read(FILE *_file, void *buff, u32 len)
{
    u16 r_len;
    struct imount *mt = _file->mt;
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;
    /* y_printf(">>>[test]:goto nor_fs read\n"); */
    if (((u32)buff % 4) != 0) {
        void *tmp_buf = malloc(512);
        r_len = recfile_read(&private_data->recfile, tmp_buf, len);
        memcpy(buff, tmp_buf, len);
        free(tmp_buf);
        return r_len;
    }
    r_len = recfile_read(&private_data->recfile, buff, len);
    return r_len;
}

static int nor_fs_close(FILE *_file)
{
    int reg;
    struct imount *mt = _file->mt;
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;
    y_printf(">>>[test]:goto nor_fs close\n");
    if (private_data->is_read_only) {
        private_data->recfile.pfs->index.index = private_data->recfile.index.index;
        private_data->recfile.pfs->index.sector = private_data->recfile.index.sector;
        private_data->is_read_only = 0;
        return private_data->recfile.w_len;
    }
    reg = close_nor_recfile(&private_data->recfile);
    return reg;
}

static int nor_fs_seek(FILE *_file, u32 offsize, int type)
{
    int reg;
    struct imount *mt = _file->mt;
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;
    y_printf(">>>[test]:goto nor_fs seek\n");
    reg = recfile_seek(&private_data->recfile, (u8) type, offsize);
    return reg;
}

static u32 nor_fs_flen(FILE *_file)
{
    /* RECFILEHEAD file_h; */
    struct imount *mt = _file->mt;
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;
    y_printf(">>>[test]:goto nor_fs_flen\n");
    r_printf(">>>[test]:pfile->len = %d\n", private_data->recfile.len);
    return private_data->recfile.len;
}

static u32 nor_fs_fpos(FILE *_file)
{
    /* RECFILEHEAD file_h; */
    struct imount *mt = _file->mt;
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;
    r_printf(">>>[test]:pfile->fpos(rw_p) = %d\n", private_data->recfile.rw_p);
    return private_data->recfile.rw_p;
}

static int nor_fs_unmount(struct imount *mt)
{
    /* int reg; */
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;
    y_printf(">>>[test]:goto nor_fs unmount\n");
    free(private_data);
    return 0;
}

int get_rec_capacity(FILE *_file)
{
    int part_capacity = 0;
    struct imount *mt = _file->mt;
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;
    part_capacity = rec_norflash_get_capacity(private_data->recfs.device);
    return part_capacity;
}

static int nor_fs_fget_attrs(FILE *_file, struct vfs_attr *attr)
{
    struct imount *mt = _file->mt;
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;
    attr->fsize = private_data->recfile.len;
    attr->sclust = private_data->recfile.addr;

    return 0;
}


static int nor_fs_delete(FILE *_file)
{
    struct imount *mt = _file->mt;
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;
    recpfs_clear(&private_data->recfile);
    return 0;
}

static int nor_fs_get_name(FILE *_file, u8 *name, int len)
{
    return nor_rec_get_priv_info(_file, name, len);
}

static u32 nor_fs_scan_dir(struct vfscan *fscan, int (*callback)(void *, void *, int), int arg)
{
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)fscan->part->private_data;
    NOR_RECFILESYSTEM *pfs = (NOR_RECFILESYSTEM *)&private_data->recfs;

    RECFILEHEAD file_h __attribute__((aligned(4)));
    u16 curr_sector = pfs->first_sector;
    u32 total_len = (u32)((u32)pfs->last_sector + 1 - (u32)pfs->first_sector) << pfs->sector_size;
    u32 addr;
    fscan->file_counter = 0;
    while (1) {
        addr = (u32)curr_sector << pfs->sector_size;
        /* r_printf(">>>[test]:addr=0x%x\n", addr); */
        recpfs_read(pfs, addr, (u8 *)(&file_h), sizeof(RECFILEHEAD));
        u16 crc = CRC16(&file_h.data_crc, sizeof(RECFILEHEAD) - 2);
        /* y_printf(">>>[test]:crc = 0x%x, file_h.len = %d, file_h.index = %d\n", crc, file_h.len, file_h.index); */
        if ((0 != crc) && (crc == file_h.head_crc) && (file_h.len <= total_len)) {
            /* r_printf(">>>[test]:addr=%d\n", addr); */
            char *sub = strrchr((const char *)file_h.name, '.');
            if (sub) {
                sub += 1;
                /* y_printf(">>>[test]:fscan->ftype, (const char *)sub = %s, %s\n", fscan->ftype, (const char *)sub); */
                if ((memcmp(fscan->ftype, "ALL", 3) == 0) || ftype_compare(fscan->ftype, (const char *)sub)) {
                    if (0 == callback(fscan, &file_h, arg)) {
                        y_printf(">>>[test]:file_h.index = 0x%x\n", file_h.index);
                        return file_h.index;
                    }
                }
            }
            if (0 != file_h.len) {
                curr_sector += file_h.len >> pfs->sector_size;
                if (file_h.len % (1L << pfs->sector_size)) {
                    curr_sector++;
                }
            } else {
                curr_sector++;
            }
        } else {
            curr_sector++;
        }
        if (curr_sector > pfs->last_sector) {
            break;
        }
    }
    return 0;
}


static int nor_fs_store_number(void *priv, void *priv1, int arg)
{
    struct vfscan *fscan = (struct vfscan *)priv;
    /* RECFILEHEAD *file_h = (RECFILEHEAD *)priv1; */
    fscan->file_number++;
    return 1;
}

static int nor_fs_search_by_number(void *priv, void *priv1, int arg)
{
    struct vfscan *fscan = (struct vfscan *)priv;
    /* RECFILEHEAD *file_h = (RECFILEHEAD *)priv1; */
    fscan->file_counter++;
    if (fscan->file_counter == arg) {
        return 0;
    }
    return 1;
}

static int nor_fs_search_by_path(void *priv, void *priv1, int arg)
{
    /* struct vfscan *fscan = (struct vfscan *)priv; */
    RECFILEHEAD *file_h = (RECFILEHEAD *)priv1;
    if (0 == memcmp(file_h->name, (char *)arg, strlen(file_h->name))) {
        return 0;
    }
    return 1;
}

static int nor_fs_search_by_sclust(void *priv, void *priv1, int arg)
{
    /* struct vfscan *fscan = (struct vfscan *)priv; */
    RECFILEHEAD *file_h = (RECFILEHEAD *)priv1;
    if (file_h->addr == arg) {
        return 0;
    }
    return 1;
}

static int nor_fs_fscan_interrupt(struct vfscan *fscan, const char *path, u8 max_deepth, int (*callback)(void))
{
    if (fscan->sort != 'n') {
        return -EINVAL;
    }

    int (*callback_new)(void *, void *, int);
    callback_new = nor_fs_store_number;
    nor_fs_scan_dir(fscan, callback_new, 0);
    y_printf(">>>[test]:fileNumber = %d\n", fscan->file_number);

    return 0;
}

static int nor_fs_fscan(struct vfscan *fscan, const char *path, u8 max_deepth)
{
    return nor_fs_fscan_interrupt(fscan, path, max_deepth, NULL);
}

static int nor_fs_fsel(struct vfscan *fscan, int sel_mode, FILE *file, int arg)
{
    y_printf("\n >>>[test]:func = %s,line= %d, sel_mode = 0x%x, arg = 0x%x\n", __FUNCTION__, __LINE__, sel_mode, arg);
    struct imount *mt = file->mt;
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;

    int (*callback)(void *, void *, int);
    if (sel_mode == FSEL_BY_NUMBER) {
        callback = nor_fs_search_by_number;
    } else if (sel_mode == FSEL_BY_SCLUST) {
        callback = nor_fs_search_by_sclust;
    } else if (sel_mode == FSEL_BY_PATH) {
        callback = nor_fs_search_by_path;
    } else {
        return -EINVAL;
    }
    u32 index = nor_fs_scan_dir(fscan, callback, arg);
    y_printf(">>>[test]:index = 0x%x\n", index);
    open_nor_recfile(index, &private_data->recfs, &private_data->recfile);
    private_data->is_read_only = 1;
    return 0;
}

static void nor_fs_fscan_release(struct vfscan *fscan)
{
    return;
}


REGISTER_VFS_EXTERN_OPERATIONS(nor_rec_fs_vfs_ops_extern) = {
    /* .frename         = __fat_frename, */
    /* .fget_free_space = __fat_fget_free_space, */
    /* .fget_attr       = __fat_fget_attr, */
    /* .fset_attr       = __fat_fset_attr, */
    /* .fget_attrs      = __fat_fget_attrs, */
    /* .ftruncate       = __fat_ftruncate, */
    /* .fset_vol        = __fat_fset_vol, */
    /* .fmove           = __fat_fmove, */
    /* .format          = __fat_format, */
    .fscan  	     = nor_fs_fscan,
    .fscan_interrupt = nor_fs_fscan_interrupt,
    .fscan_release 	 = nor_fs_fscan_release,
    .fsel	         = nor_fs_fsel,
};

REGISTER_VFS_OPERATIONS(nor_rec_fs_vfs_ops) = {
    .fs_type         = "rec_fs",
    .mount           = nor_fs_mount,
    .unmount	     = nor_fs_unmount,
    .fopen	         = nor_fs_open,
    .fwrite          = nor_fs_write,
    .fread        	 = nor_fs_read,
    .fseek 		     = nor_fs_seek,
    .flen 		     = nor_fs_flen,
    .fpos 		     = nor_fs_fpos,
    .fclose          = nor_fs_close,
    .fget_name       = nor_fs_get_name,
    .ops_extern      = (vfs_extern *) &nor_rec_fs_vfs_ops_extern,
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void clear_norfs_allfile(struct imount *mt)
{
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;
    recfile_idx_clear(&private_data->recfs);
    private_data->recfs.total_file = 0;
    private_data->recfs.index.index = 0;
    private_data->recfs.index.sector = private_data->recfs.first_sector;
}

void nor_get_data_info(FILE *_file, u32 *s_addr, u32 *part_size)
{
    struct imount *mt = _file->mt;
    struct nor_fs_rec *private_data = (struct nor_fs_rec *)mt->part.private_data;
    u32 start_addr, size;
    rec_norflash_get_part_info(private_data->recfs.device, &start_addr, &size);
    *s_addr = start_addr + private_data->recfile.addr;
    *part_size = size;
}


