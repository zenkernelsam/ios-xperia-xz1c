// _tcp_rexmit @ 0x100446a48
__int64 __fastcall tcp_rexmit(__int64 a1)
{
  _QWORD *v1; // x8
  _QWORD *v2; // x9
  _QWORD *v3; // x10
  int v4; // w8
  char v5; // w8

  v1 = *(_QWORD **)(a1 + 176);
  if ( v1 && *(_BYTE *)(v1[1] + 22LL) == 1 )
  {
    *(_QWORD *)(a1 + 176) = *v1;
    v2 = (_QWORD *)(a1 + 168);
    do
    {
      v3 = v2;
      v2 = (_QWORD *)*v2;
    }
    while ( v2 && (int)(bswap32(*(_DWORD *)(v2[3] + 4LL)) - bswap32(*(_DWORD *)(v1[3] + 4LL))) < 0 );
    *v1 = v2;
    *v3 = v1;
    v4 = *(unsigned __int8 *)(a1 + 122);
    if ( v4 != 255 )
      *(_BYTE *)(a1 + 122) = v4 + 1;
    v5 = 0;
    *(_DWORD *)(a1 + 108) = 0;
  }
  else
  {
    return (unsigned int)-6;
  }
  return (unsigned int)v5;
}
