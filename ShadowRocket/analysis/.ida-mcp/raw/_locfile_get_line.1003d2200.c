// _locfile_get_line @ 0x1003d2200
__int64 __fastcall locfile_get_line(__int64 a1, int a2)
{
  int v2; // w8
  int *v3; // x9
  int v4; // t1

  if ( *(_DWORD *)(a1 + 24) <= a2 )
    sub_100524994();
  v2 = 0;
  v3 = (int *)(*(_QWORD *)(a1 + 32) + 4LL);
  do
  {
    v4 = *v3++;
    ++v2;
  }
  while ( v4 <= a2 );
  if ( *(_DWORD *)(a1 + 40) < v2 )
    sub_1005249BC();
  return (unsigned int)(v2 - 1);
}
