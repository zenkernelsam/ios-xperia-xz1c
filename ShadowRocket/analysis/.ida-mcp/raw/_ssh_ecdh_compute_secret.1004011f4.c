// _ssh_ecdh_compute_secret @ 0x1004011f4
__int64 __fastcall ssh_ecdh_compute_secret(_QWORD *a1, __int64 a2, __int64 a3, __int64 a4, _QWORD *a5)
{
  __int64 result; // x0
  __int64 v11; // x25
  __int64 v12; // x0
  __int64 v13; // x22
  int v14; // w0
  int v15; // w20

  if ( !a1 )
    return 0xFFFFFFFFLL;
  result = 0xFFFFFFFFLL;
  if ( a5 && a4 && a2 && *a1 )
  {
    v11 = sub_100253984(*a1);
    v12 = sub_100269AA4();
    if ( v12 )
    {
      v13 = v12;
      if ( (unsigned int)sub_10026C294(v11, v12, a2, a3, 0) )
      {
        v14 = sub_100269A7C(v11);
        v15 = sub_1002C7C30(a4, (unsigned int)(v14 + 7) >> 3, v13, *a1, 0);
        sub_100269B98(v13);
        if ( v15 >= 1 )
        {
          *a5 = (unsigned int)v15;
          return 0;
        }
      }
      else
      {
        sub_100269B98(v13);
      }
    }
    return 0xFFFFFFFFLL;
  }
  return result;
}
