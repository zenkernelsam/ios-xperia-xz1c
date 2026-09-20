// _hmac_sha1_init @ 0x1002351a4
__int64 __fastcall hmac_sha1_init(__int64 result, unsigned __int8 *a2, unsigned __int64 a3)
{
  CC_SHA1_CTX *v5; // x19
  __int64 v6; // x8
  unsigned __int8 v7; // w13
  unsigned __int8 data[64]; // [xsp+4h] [xbp-7Ch] BYREF
  unsigned __int8 md[20]; // [xsp+44h] [xbp-3Ch] BYREF

  if ( result )
  {
    v5 = (CC_SHA1_CTX *)result;
    *(_OWORD *)(result + 128) = 0u;
    *(_OWORD *)(result + 144) = 0u;
    *(_OWORD *)(result + 96) = 0u;
    *(_OWORD *)(result + 112) = 0u;
    *(_OWORD *)(result + 64) = 0u;
    *(_OWORD *)(result + 80) = 0u;
    *(_OWORD *)(result + 32) = 0u;
    *(_OWORD *)(result + 48) = 0u;
    *(_OWORD *)result = 0u;
    *(_OWORD *)(result + 16) = 0u;
    CC_SHA1_Init((CC_SHA1_CTX *)result);
    if ( a3 >= 0x41 )
    {
      CC_SHA1_Update(v5, a2, a3);
      a2 = md;
      CC_SHA1_Final(md, v5);
      CC_SHA1_Init(v5);
      a3 = 20;
    }
    else if ( !a3 )
    {
LABEL_9:
      memset(&data[a3], 54, 64 - a3);
      memset((char *)&v5[1] + a3, 92, 64 - a3);
      return CC_SHA1_Update(v5, data, 0x40u);
    }
    v6 = 0;
    do
    {
      v7 = a2[v6];
      data[v6] = v7 ^ 0x36;
      *((_BYTE *)&v5[1].h0 + v6++) = v7 ^ 0x5C;
    }
    while ( a3 != v6 );
    if ( a3 > 0x3F )
      return CC_SHA1_Update(v5, data, 0x40u);
    goto LABEL_9;
  }
  return result;
}
