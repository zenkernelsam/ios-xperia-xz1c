// _aez_ref_encrypt @ 0x100245f9c
void __fastcall aez_ref_encrypt(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        const void *a9,
        unsigned int a10,
        void *a11)
{
  char *v14; // x23
  __int64 v15; // x4
  _BYTE v16[16]; // [xsp+8h] [xbp-58h] BYREF

  sub_100245C4C(a1, a2, a3, a4, a5, a6, a7, (unsigned int)(8 * a8), v16);
  if ( a10 )
  {
    v14 = (char *)malloc(a10 + (unsigned int)a8);
    memcpy(v14, a9, a10);
    bzero(&v14[a10], (unsigned int)a8);
    if ( a10 + (_DWORD)a8 )
    {
      v15 = a10 + (unsigned int)a8;
      if ( a10 + (unsigned int)a8 > 0x1F )
        sub_100246990(a1, a2, v16, v14, v15, 0, v14);
      else
        sub_100246524(a1, a2, v16, v14, v15, 0, v14);
    }
    memcpy(a11, v14, a10 + (unsigned int)a8);
    free(v14);
  }
  else
  {
    sub_100245E88(a1, a2, v16, a8, a11);
  }
}
