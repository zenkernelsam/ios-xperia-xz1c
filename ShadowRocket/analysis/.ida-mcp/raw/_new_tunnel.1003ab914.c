// _new_tunnel @ 0x1003ab914 size=0x8c
_QWORD *__fastcall new_tunnel(__int64 a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5, __int64 a6, int a7)
{
  _QWORD *v9; // x19

  v9 = malloc(0x4B8u);
  v9[149] = a6;
  *((_DWORD *)v9 + 300) = a7;
  if ( (wireguard_device_init(v9) & 1) == 0 )
  {
    free(v9);
    return 0;
  }
  return v9;
}