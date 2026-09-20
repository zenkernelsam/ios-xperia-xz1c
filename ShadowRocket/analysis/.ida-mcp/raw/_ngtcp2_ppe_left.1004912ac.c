// _ngtcp2_ppe_left @ 0x1004912ac
unsigned __int64 __fastcall ngtcp2_ppe_left(_QWORD *a1)
{
  unsigned __int64 v1; // x8
  unsigned __int64 v2; // x9
  bool v3; // cf
  unsigned __int64 v4; // x8

  v1 = a1[1] - a1[3];
  v2 = *(_QWORD *)(a1[4] + 8LL);
  v3 = v1 >= v2;
  v4 = v1 - v2;
  if ( v3 )
    return v4;
  else
    return 0;
}
