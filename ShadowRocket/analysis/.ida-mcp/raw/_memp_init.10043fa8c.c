// _memp_init @ 0x10043fa8c
void memp_init()
{
  __int64 i; // x8
  unsigned __int16 *v1; // x10
  int v2; // w11
  _QWORD *v3; // x12
  __int64 v4; // x13
  _QWORD *v5; // x14

  for ( i = 0; i != 8; ++i )
  {
    v1 = (unsigned __int16 *)*(&memp_pools + i);
    **((_QWORD **)v1 + 2) = 0;
    v2 = v1[1];
    if ( v1[1] )
    {
      v3 = (_QWORD *)((*((_QWORD *)v1 + 1) + 7LL) & 0xFFFFFFFFFFFFFFF8LL);
      v4 = *v1;
      do
      {
        v5 = (_QWORD *)*((_QWORD *)v1 + 2);
        *v3 = *v5;
        *v5 = v3;
        v3 = (_QWORD *)((char *)v3 + v4);
        --v2;
      }
      while ( v2 );
    }
  }
}
