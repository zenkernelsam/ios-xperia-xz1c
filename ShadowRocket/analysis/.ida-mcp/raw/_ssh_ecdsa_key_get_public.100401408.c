// _ssh_ecdsa_key_get_public @ 0x100401408
__int64 __fastcall ssh_ecdsa_key_get_public(_QWORD *a1, __int64 a2, __int64 *a3)
{
  __int64 result; // x0
  __int64 v7; // x21
  __int64 v8; // x22
  __int64 v9; // x0
  __int64 v10; // x0
  __int64 v11; // x8

  if ( !a1 )
    return 0xFFFFFFFFLL;
  result = 0xFFFFFFFFLL;
  if ( a3 && a2 && *a1 )
  {
    v7 = sub_100253984(*a1);
    v8 = sub_1002537C0(*a1);
    v9 = sub_10026DC84(v7, v8, 4, 0, 0, 0);
    if ( v9 && (v10 = sub_10026DC84(v7, v8, 4, a2, v9, 0)) != 0 )
    {
      v11 = v10;
      *a3 = v11;
      return 0;
    }
    else
    {
      return 0xFFFFFFFFLL;
    }
  }
  return result;
}
