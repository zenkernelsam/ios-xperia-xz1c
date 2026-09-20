// _ngtcp2_balloc_clear @ 0x10046f69c
__int64 __fastcall ngtcp2_balloc_clear(_QWORD *a1)
{
  _QWORD *v2; // x1
  _QWORD *v3; // x20

  v2 = (_QWORD *)a1[2];
  if ( v2 )
  {
    do
    {
      v3 = (_QWORD *)*v2;
      ngtcp2_mem_free(*a1, v2);
      v2 = v3;
    }
    while ( v3 );
  }
  a1[2] = 0;
  return ngtcp2_buf_init(a1 + 3, "", 0);
}
