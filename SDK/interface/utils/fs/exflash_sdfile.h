/*********************************************************************************************
    *   Filename        : exflash_sdfile.h

    *   Description     : 本文件存放外挂flash文件系统(exflash_sdfile)的数据结构声明和接口声明

    *   Author          : LiFuYong

    *   Email           : lifuyong@zh-jieli.com

    *   Last modifiled  : 2022-03-30 13:50

    *   Copyright:(c)JIELI  2022-2030  @ , All Rights Reserved.
*********************************************************************************************/
#ifndef __EXFLASH_SDFILE__H__
#define __EXFLASH_SDFILE__H__


u32 init_ex_sdfile_hdl(void);

int set_res_startaddr(int offset);

#endif /* #ifndef __EXFLASH_SDFILE__H__ */

