// _lwip_cpu_in_cksum @ 0x10043d5c4
__int64 __fastcall lwip_cpu_in_cksum(
        uint32x4_t *a1,
        __int64 a2,
        unsigned __int64 a3,
        __n128 a4,
        __n128 a5,
        __n128 a6,
        uint64x2_t a7,
        __n128 a8,
        __n128 a9,
        __n128 a10,
        __n128 a11)
{
  unsigned __int64 v11; // x8
  unsigned __int64 v12; // x10
  __int64 v13; // x9
  __int64 v14; // x11
  __int64 v15; // x12
  __int64 v16; // x13
  unsigned __int32 v17; // t1
  unsigned __int64 v19; // x8
  __int64 *v20[3]; // [xsp+0h] [xbp-20h] BYREF
  int v21; // [xsp+18h] [xbp-8h]

  if ( (unsigned int)a2 > 0x40 || (a2 & 3) != 0 )
  {
    v20[0] = 0;
    v20[1] = 0;
    v20[2] = (__int64 *)a1;
    v21 = a2;
    return lwip_cpu_in_cksum_mbuf(v20, a2, 0, a3, a4, a5, a6, a7, a8, a9, a10, a11);
  }
  v11 = (unsigned int)a3;
  if ( (_DWORD)a2 )
  {
    if ( (_DWORD)a2 == 20 )
    {
      v12 = a1->u32[0];
      v13 = 4;
      v14 = 3;
      v15 = 2;
      v16 = 1;
    }
    else
    {
      if ( (_DWORD)a2 != 32 )
      {
        do
        {
          v17 = a1->i32[0];
          a1 = (uint32x4_t *)((char *)a1 + 4);
          v11 += v17;
          LODWORD(a2) = a2 - 4;
        }
        while ( (_DWORD)a2 );
        goto LABEL_12;
      }
      v12 = vaddlvq_u32(*a1);
      v13 = 7;
      v14 = 6;
      v15 = 5;
      v16 = 4;
    }
    v11 = v12 + (unsigned int)a3 + a1->u32[v16] + a1->u32[v15] + (unsigned __int64)a1->u32[v14] + a1->u32[v13];
  }
LABEL_12:
  v19 = ((HIDWORD(v11) + (unsigned int)v11) >> 16) + (unsigned __int16)(WORD2(v11) + v11);
  return (unsigned __int16)(WORD1(v19) + v19 + (((unsigned int)(v19 >> 16) + (unsigned __int16)v19) >> 16));
}
