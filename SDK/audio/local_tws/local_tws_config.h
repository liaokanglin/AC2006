
#ifndef _LOCAL_TWS_CONFIG_H_
#define _LOCAL_TWS_CONFIG_H_

#include "typedef.h"
#include "generic/list.h"
#include "codec/sbc_enc_source.h"
#include "codec/sbc.h"
#include "jlstream.h"

int local_tws_get_sbc_enc_fmt(sbc_t *sbc_param, u32 sample_rate);

int local_tws_get_enc_fmt(struct stream_enc_fmt *fmt);



#endif
