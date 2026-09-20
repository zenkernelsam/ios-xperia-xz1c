// _gen_destructure_alt @ 0x1003ba768
double __fastcall gen_destructure_alt(__int64 *a1, __int64 a2)
{
  __int64 *v4; // x9
  __int64 v5; // x0

  if ( a1 )
  {
    v4 = a1;
    do
    {
      if ( *((_DWORD *)v4 + 4) == 8 )
        *((_DWORD *)v4 + 4) = 41;
      v4 = (__int64 *)*v4;
    }
    while ( v4 );
  }
  v5 = jv_mem_alloc(160);
  *(_QWORD *)v5 = 0;
  *(_QWORD *)(v5 + 8) = 0;
  *(_DWORD *)(v5 + 16) = 40;
  *(_DWORD *)(v5 + 152) = -1;
  *(_QWORD *)(v5 + 88) = 0;
  *(_QWORD *)(v5 + 96) = 0;
  *(_QWORD *)(v5 + 104) = -1;
  *(_QWORD *)(v5 + 128) = 0;
  *(_QWORD *)(v5 + 136) = 0;
  *(_QWORD *)(v5 + 72) = -1;
  *(_QWORD *)(v5 + 80) = 0;
  *(_QWORD *)(v5 + 64) = 0;
  *(_QWORD *)(v5 + 112) = a1;
  *(_QWORD *)(v5 + 120) = a2;
  return NAN;
}
