// _tcp_send_fin @ 0x10044634c
__int64 __fastcall tcp_send_fin(__int64 a1)
{
  _QWORD *v1; // x8
  _QWORD *v2; // x9
  __int64 v3; // x8

  v1 = *(_QWORD **)(a1 + 168);
  if ( !v1 )
    return tcp_enqueue_flags(a1, 1);
  do
  {
    v2 = v1;
    v1 = (_QWORD *)*v1;
  }
  while ( v1 );
  v3 = v2[3];
  if ( (*(_WORD *)(v3 + 12) & 0x700) != 0 )
    return tcp_enqueue_flags(a1, 1);
  *(_WORD *)(v3 + 12) |= 0x100u;
  *(_WORD *)(a1 + 82) |= 0x20u;
  return 0;
}
