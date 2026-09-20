// _tcp_seg_copy @ 0x100443a3c
_QWORD *__fastcall tcp_seg_copy(_OWORD *a1)
{
  _QWORD *v2; // x0
  _QWORD *v3; // x19
  __int128 v4; // q0

  v2 = memp_malloc(2u);
  v3 = v2;
  if ( v2 )
  {
    v4 = a1[1];
    *(_OWORD *)v2 = *a1;
    *((_OWORD *)v2 + 1) = v4;
    pbuf_ref(v2[1]);
  }
  return v3;
}
