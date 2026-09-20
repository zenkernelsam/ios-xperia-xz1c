// _endpoint_select_best @ 0x10039d220
__int64 __fastcall endpoint_select_best(__int64 result)
{
  __int64 v1; // x19
  uint64_t v2; // x0
  __int64 v3; // x12
  __int64 v4; // x13
  _BYTE *v5; // x14
  int v6; // w8
  int v7; // w10
  int v8; // w9
  unsigned int v9; // w3
  int v10; // w11
  unsigned int v11; // w16
  int v12; // w15
  unsigned int v13; // w2
  int v14; // w4
  int v16; // w5
  unsigned int v17; // w5
  int v19; // w9
  int v20; // w8

  if ( !result )
    return result;
  v1 = result;
  if ( !*(_DWORD *)(result + 3944) )
  {
    *(_DWORD *)(result + 3948) = -1;
    return 0;
  }
  v2 = wireguard_sys_now_ns();
  v3 = *(unsigned int *)(v1 + 3944);
  if ( (int)v3 < 1 )
  {
    v8 = -1;
    v7 = -1;
    v6 = -1;
LABEL_50:
    v10 = v6;
    goto LABEL_52;
  }
  v4 = 0;
  v5 = (_BYTE *)(v1 + 217);
  v6 = -1;
  v7 = -1;
  v8 = -1;
  v9 = -1;
  v10 = -1;
  v11 = -1;
  v12 = -1;
  v13 = -1;
  do
  {
    if ( *(v5 - 1) != 1 )
      goto LABEL_35;
    v14 = *(_DWORD *)(v5 - 113);
    if ( v14 == 4 )
    {
      if ( (*v5 & 1) == 0 || *(_QWORD *)(v5 - 41) <= v2 )
        goto LABEL_35;
    }
    else if ( (unsigned int)(v14 - 1) > 1 )
    {
      if ( v14 == 3 )
      {
        if ( v7 < 0 )
          v7 = v4;
        goto LABEL_22;
      }
    }
    else if ( *(_QWORD *)(v5 - 9) > v2 )
    {
      goto LABEL_35;
    }
    if ( v8 < 0 && v14 != 4 )
      v8 = v4;
LABEL_22:
    if ( *v5 == 1 )
    {
      v16 = *(_DWORD *)(v5 - 17);
      if ( !v16 )
        v16 = -2;
      v17 = v16 + 10000 * *(unsigned __int16 *)(v5 - 13);
      if ( v14 == 4 )
      {
        if ( v17 < v9 )
        {
          v10 = v4;
          v9 = v17;
        }
      }
      else if ( v14 == 3 )
      {
        if ( v17 < v13 )
        {
          v13 = v17;
          v6 = v4;
        }
      }
      else if ( v17 < v11 )
      {
        v12 = v4;
        v11 = v17;
      }
    }
LABEL_35:
    ++v4;
    v5 += 120;
  }
  while ( v3 != v4 );
  if ( (v12 & 0x80000000) == 0 )
  {
    if ( (v11 - v13) >> 4 >= 0xC35 && v10 <= -1 )
      v19 = v6;
    else
      v19 = v12;
    if ( v11 <= v13 )
      v19 = v12;
    if ( v6 >= 0 )
      v20 = v19;
    else
      v20 = v12;
    goto LABEL_59;
  }
  if ( v10 < 0 )
    goto LABEL_50;
LABEL_52:
  if ( v8 >= 0 )
    v20 = v8;
  else
    v20 = v10;
  if ( v7 >= 0 )
    v20 = v7;
  if ( v10 >= 0 )
    v20 = v10;
LABEL_59:
  *(_DWORD *)(v1 + 3948) = v20;
  if ( v20 < 0 )
    return 0;
  else
    return v1 + 120LL * (unsigned int)v20 + 104;
}
