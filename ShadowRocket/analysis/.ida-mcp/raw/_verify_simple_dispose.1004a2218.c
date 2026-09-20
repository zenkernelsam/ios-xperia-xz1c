// _verify_simple_dispose @ 0x1004a2218
void __fastcall verify_simple_dispose(_QWORD *a1)
{
  __int64 v2; // x20

  v2 = a1[9];
  *(_DWORD *)(v2 + 12) = 0;
  if ( *(_QWORD *)v2 )
    free(*(void **)v2);
  free((void *)v2);
  a1[9] = 0;
  dispose_obfs(a1);
}
