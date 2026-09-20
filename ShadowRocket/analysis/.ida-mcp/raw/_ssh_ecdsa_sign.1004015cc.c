// _ssh_ecdsa_sign @ 0x1004015cc
__int64 __fastcall ssh_ecdsa_sign(
        __int64 *a1,
        __int64 a2,
        int a3,
        __int64 a4,
        _QWORD *a5,
        __int64 a6,
        _QWORD *a7,
        __int64 a8,
        __int64 a9,
        __int64 a10)
{
  __int64 v11; // x8
  __int64 result; // x0
  __int64 v17; // x0
  __int64 v18; // x23
  int v19; // w24
  int v20; // w25
  __int64 v21; // [xsp+0h] [xbp-50h] BYREF
  __int64 v22; // [xsp+8h] [xbp-48h] BYREF

  if ( !a1 )
    return 0xFFFFFFFFLL;
  v11 = *a1;
  if ( !*a1 )
    return 0xFFFFFFFFLL;
  result = 0xFFFFFFFFLL;
  if ( a7 && a6 && a5 && a4 && a2 && *((_DWORD *)a1 + 3) )
  {
    v17 = sub_1002C8A18(a2, a3, v11);
    if ( v17 )
    {
      v18 = v17;
      v21 = 0;
      v22 = 0;
      sub_1002C8884(v17, &v22, &v21);
      v19 = sub_10025215C(v22);
      v20 = sub_10025215C(v21);
      sub_100252B30(v22, a4);
      sub_100252B30(v21, a6);
      *a5 = v19;
      *a7 = v20;
      sub_100274568(v18);
      return 0;
    }
    else
    {
      return 0xFFFFFFFFLL;
    }
  }
  return result;
}
