// _ssh_dh_generate_keypair @ 0x1003ff3c8
__int64 __fastcall ssh_dh_generate_keypair(_QWORD *a1, _QWORD *a2, _QWORD *a3)
{
  int v6; // w0
  int v7; // w22
  void *v8; // x0
  __int64 v9; // x23
  int v10; // w0
  unsigned int v11; // w23

  if ( !a1 )
    return 0xFFFFFFFFLL;
  v6 = sub_1002520E8(*a1);
  if ( !(unsigned int)sub_100263840(a1[2], (unsigned int)(v6 - 1), 0, 0) )
    return 0xFFFFFFFFLL;
  if ( !(unsigned int)sub_1002A62D8(a1[3], a1[1], a1[2], *a1, a1[4]) )
    return 0xFFFFFFFFLL;
  v7 = sub_10025215C(a1[3]);
  v8 = malloc(v7 + 1);
  *a2 = v8;
  if ( !v8 )
    return 0xFFFFFFFFLL;
  v9 = a1[3];
  v10 = sub_1002520E8(v9);
  if ( (unsigned int)sub_100256634(v9, (unsigned int)(v10 - 1)) )
  {
    *(_BYTE *)*a2 = 0;
    v11 = 1;
  }
  else
  {
    v11 = 0;
  }
  sub_100252B30(a1[3], *a2 + v11);
  *a3 = (int)(v11 + v7);
  return 0;
}
