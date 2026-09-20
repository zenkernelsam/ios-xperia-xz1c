// _VLESS_ENC_new @ 0x1004c9424
_QWORD *__fastcall VLESS_ENC_new(unsigned int *a1)
{
  _QWORD *v2; // x0
  _QWORD *v3; // x19
  unsigned int v4; // w8
  int v5; // w0
  unsigned int v6; // w8

  if ( !a1 )
    return 0;
  v2 = calloc(1u, 0x418u);
  v3 = v2;
  if ( v2 )
  {
    *(_DWORD *)v2 = 1;
    do
      v4 = __ldxr(a1);
    while ( __stxr(v4 + 1, a1) );
    v2[1] = a1;
    v5 = sub_100267E24();
    v6 = a1[62];
    *((_DWORD *)v3 + 11) = v5;
    *((_DWORD *)v3 + 12) = v6;
    v3[116] = 0x2000;
    v3[120] = 8208;
    *((_DWORD *)v3 + 258) = -1;
  }
  return v3;
}
