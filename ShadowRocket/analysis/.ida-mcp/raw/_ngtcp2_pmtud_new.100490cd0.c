// _ngtcp2_pmtud_new @ 0x100490cd0
__int64 __fastcall ngtcp2_pmtud_new(
        _QWORD *a1,
        unsigned __int64 a2,
        unsigned __int64 a3,
        __int64 a4,
        unsigned __int16 *a5,
        __int64 a6,
        __int64 a7)
{
  _QWORD *v14; // x0
  unsigned __int16 *v15; // x9
  __int64 v16; // x10
  __int64 v17; // x11
  unsigned __int64 v18; // x12
  unsigned int v19; // t1
  __int64 v21; // x8

  v14 = (_QWORD *)ngtcp2_mem_malloc(a7, 80);
  if ( !v14 )
    return 4294966795LL;
  *v14 = a7;
  v14[1] = 0;
  v14[2] = 0;
  v14[3] = -1;
  v14[4] = a4;
  v14[5] = a2;
  v14[6] = a3;
  v14[7] = -1;
  if ( a6 )
    v15 = a5;
  else
    v15 = (unsigned __int16 *)&unk_100800FE4;
  v16 = 4;
  if ( a6 )
    v16 = a6;
  v17 = 1;
  v14[8] = v15;
  v14[9] = v16;
  do
  {
    v19 = *v15++;
    v18 = v19;
    if ( v19 <= a3 && v18 > a2 )
      break;
    v14[1] = v17++;
    --v16;
  }
  while ( v16 );
  v21 = 0;
  *a1 = v14;
  return v21;
}
