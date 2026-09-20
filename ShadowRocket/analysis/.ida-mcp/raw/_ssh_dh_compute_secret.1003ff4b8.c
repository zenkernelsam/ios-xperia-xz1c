// _ssh_dh_compute_secret @ 0x1003ff4b8
__int64 __fastcall ssh_dh_compute_secret(_QWORD *a1, __int64 a2, int a3, _BYTE **a4, _QWORD *a5)
{
  __int64 v10; // x21
  __int64 v11; // x0
  __int64 v12; // x19
  int v13; // w23
  _BYTE *v14; // x0
  int v15; // w0
  int v16; // w24

  if ( !a1 )
    return 0xFFFFFFFFLL;
  v10 = sub_100251C08();
  v11 = sub_100251C08();
  v12 = v11;
  if ( v10
    && v11
    && (sub_100252784(a2, a3, v10), (unsigned int)sub_1002A62D8(v12, v10, a1[2], *a1, a1[4]))
    && (v13 = sub_10025215C(v12), v14 = malloc(v13 + 1), (*a4 = v14) != 0) )
  {
    v15 = sub_1002520E8(v12);
    if ( (unsigned int)sub_100256634(v12, (unsigned int)(v15 - 1)) )
    {
      **a4 = 0;
      v16 = 1;
    }
    else
    {
      v16 = 0;
    }
    sub_100252B30(v12, &(*a4)[v16]);
    *a5 = v16 + v13;
    sub_100251C98(v10);
    sub_100251C98(v12);
    return 0;
  }
  else
  {
    sub_100251C98(v10);
    sub_100251C98(v12);
    return 0xFFFFFFFFLL;
  }
}
