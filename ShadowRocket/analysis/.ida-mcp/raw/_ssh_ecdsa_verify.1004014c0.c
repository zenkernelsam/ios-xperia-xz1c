// _ssh_ecdsa_verify @ 0x1004014c0
__int64 __fastcall ssh_ecdsa_verify(_QWORD *a1, __int64 a2, int a3, __int64 a4, int a5, __int64 a6, int a7)
{
  __int64 result; // x0
  __int64 v15; // x0
  __int64 v16; // x19
  __int64 v17; // x25
  __int64 v18; // x0
  __int64 v19; // x23
  int v20; // w20

  if ( !a1 )
    return 0xFFFFFFFFLL;
  result = 0xFFFFFFFFLL;
  if ( a6 && a4 && a2 && *a1 )
  {
    v15 = sub_1002C87F4(0xFFFFFFFFLL);
    if ( v15 )
    {
      v16 = v15;
      v17 = sub_100252784(a2, a3, 0);
      v18 = sub_100252784(a4, a5, 0);
      v19 = v18;
      if ( v17 && v18 )
      {
        sub_1002C88DC(v16, v17, v18);
        v20 = sub_1002C8960(a6, a7, v16, *a1);
        sub_100274568(v16);
        if ( v20 == 1 )
          return 0;
        else
          return 0xFFFFFFFFLL;
      }
      if ( v17 )
        sub_100251C98(v17);
      if ( v19 )
        sub_100251C98(v19);
      sub_100274568(v16);
    }
    return 0xFFFFFFFFLL;
  }
  return result;
}
