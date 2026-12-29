#pragma once
#include <openssl/hmac.h>
#define MBEDTLS_MD_SHA256 1
using mbedtls_md_info_t=EVP_MD;
inline const EVP_MD*mbedtls_md_info_from_type(int){return EVP_sha256();}
inline int mbedtls_md_hmac(const EVP_MD*md,const unsigned char*key,size_t keys,const unsigned char*data,size_t n,unsigned char*out){return HMAC(md,key,keys,data,n,out,nullptr)?0:-1;}
