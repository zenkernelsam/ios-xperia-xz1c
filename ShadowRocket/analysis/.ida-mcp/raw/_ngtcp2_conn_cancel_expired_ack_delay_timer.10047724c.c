// _ngtcp2_conn_cancel_expired_ack_delay_timer @ 0x10047724c
__int64 __fastcall ngtcp2_conn_cancel_expired_ack_delay_timer(__int64 result, unsigned __int64 a2)
{
  unsigned __int64 v2; // x8
  unsigned __int64 v3; // x9
  __int64 v4; // x9
  unsigned __int64 v5; // x11
  __int64 v7; // x9
  unsigned __int64 v8; // x11
  unsigned __int64 v10; // x10
  unsigned __int64 v11; // x11
  unsigned __int64 v12; // x8

  v2 = *(_QWORD *)(result + 7208);
  v3 = *(_QWORD *)(result + 8232) >> 3;
  if ( v3 <= 1 )
    v3 = 1;
  if ( v2 >= v3 )
    v2 = v3;
  v4 = *(_QWORD *)(result + 704);
  if ( v4 && (*(_WORD *)(v4 + 1304) & 0x100) == 0 )
  {
    v5 = *(_QWORD *)(v4 + 1224);
    if ( v5 != -1 && v5 <= a2 )
      *(_WORD *)(v4 + 1304) |= 0x100u;
  }
  v7 = *(_QWORD *)(result + 712);
  if ( v7 && (*(_WORD *)(v7 + 1304) & 0x100) == 0 )
  {
    v8 = *(_QWORD *)(v7 + 1224);
    if ( v8 != -1 && v8 <= a2 )
      *(_WORD *)(v7 + 1304) |= 0x100u;
  }
  if ( (*(_WORD *)(result + 2024) & 0x100) == 0 )
  {
    v10 = *(_QWORD *)(result + 1944);
    v11 = ~v2;
    v12 = v10 + v2;
    if ( v10 < v11 && v12 <= a2 )
      *(_WORD *)(result + 2024) |= 0x100u;
  }
  return result;
}
