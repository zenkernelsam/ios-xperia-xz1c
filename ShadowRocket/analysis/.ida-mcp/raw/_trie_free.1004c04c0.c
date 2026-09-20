// _trie_free @ 0x1004c04c0
__int64 __fastcall trie_free(void **a1)
{
  _QWORD *v2; // x20
  void *v3; // x0

  if ( a1 )
  {
    v2 = *a1;
    if ( *a1 )
    {
      if ( *v2 )
      {
        (*(void (__fastcall **)(_QWORD))(*(_QWORD *)*v2 + 8LL))(*v2);
        *v2 = 0;
      }
      v3 = (void *)v2[5];
      if ( v3 )
      {
        munmap(v3, v2[6]);
        v2[5] = 0;
      }
      free(*a1);
    }
    free(a1);
  }
  return 0;
}
