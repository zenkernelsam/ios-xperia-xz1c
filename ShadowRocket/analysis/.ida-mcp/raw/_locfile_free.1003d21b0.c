// _locfile_free @ 0x1003d21b0
void __fastcall locfile_free(void *a1)
{
  int v1; // w8

  v1 = *((_DWORD *)a1 + 16) - 1;
  *((_DWORD *)a1 + 16) = v1;
  if ( !v1 )
  {
    jv_free(*(_QWORD *)a1, *((_QWORD **)a1 + 1));
    jv_mem_free(*((void **)a1 + 4));
    jv_mem_free(*((void **)a1 + 2));
    jv_mem_free(a1);
  }
}
