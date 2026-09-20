// _wa_sudoku_httpmask_websocket_read_frame_view @ 0x1004bce80
__int64 __fastcall wa_sudoku_httpmask_websocket_read_frame_view(char *a1, unsigned __int64 a2, __int64 a3)
{
  __int64 v3; // x8
  char v4; // w8
  unsigned int v6; // w11
  unsigned int v7; // w8
  unsigned int v9; // w10
  unsigned __int64 v10; // x9
  __int64 v11; // x12
  __int64 v12; // x12
  int v13; // w11

  v3 = 0xFFFFFFFFLL;
  if ( !a1 || !a3 )
    return v3;
  *(_OWORD *)(a3 + 16) = 0u;
  *(_OWORD *)(a3 + 32) = 0u;
  *(_OWORD *)a3 = 0u;
  if ( a2 < 2 )
    return 0;
  v4 = *a1;
  if ( (*a1 & 0x70) != 0 )
    return 0xFFFFFFFFLL;
  v6 = v4 & 0xF;
  *(_BYTE *)a3 = v4 & 0xF;
  v7 = (unsigned __int8)*a1;
  *(_DWORD *)(a3 + 4) = v7 >> 7;
  if ( v6 > 0xA || ((1 << v6) & 0x707) == 0 )
    return 0xFFFFFFFFLL;
  v9 = (unsigned __int8)a1[1];
  *(_DWORD *)(a3 + 8) = v9 >> 7;
  v10 = a1[1] & 0x7F;
  if ( (_DWORD)v10 != 126 )
  {
    if ( (_DWORD)v10 != 127 )
    {
      v11 = 2;
      goto LABEL_24;
    }
    if ( a2 < 0xA )
      return 0;
    if ( (a1[2] & 0x80000000) == 0 )
    {
      v12 = 0;
      v10 = 0;
      do
        v10 = (unsigned __int8)a1[v12++ + 2] | (v10 << 8);
      while ( v12 != 8 );
      if ( v10 - 4194305 >= 0xFFFFFFFFFFC0FFFFLL )
      {
        v11 = 10;
        goto LABEL_24;
      }
    }
    return 0xFFFFFFFFLL;
  }
  if ( a2 < 4 )
    return 0;
  v10 = __rev16(*((unsigned __int16 *)a1 + 1));
  if ( (unsigned int)v10 < 0x7E )
    return 0xFFFFFFFFLL;
  v11 = 4;
LABEL_24:
  if ( v6 < 8 || (v13 = (char)v7, v3 = 0xFFFFFFFFLL, v13 < 0) && v10 <= 0x7D )
  {
    if ( (char)v9 < 0 )
    {
      if ( v11 + 4 > a2 )
        return 0;
      *(_DWORD *)(a3 + 40) = *(_DWORD *)&a1[v11];
      v11 += 4;
    }
    if ( v11 + v10 <= a2 )
    {
      *(_QWORD *)(a3 + 16) = &a1[v11];
      *(_QWORD *)(a3 + 24) = v10;
      *(_QWORD *)(a3 + 32) = v11 + v10;
      return 1;
    }
    return 0;
  }
  return v3;
}
