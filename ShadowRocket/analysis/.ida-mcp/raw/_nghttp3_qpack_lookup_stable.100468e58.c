// _nghttp3_qpack_lookup_stable @ 0x100468e58
__int64 __usercall nghttp3_qpack_lookup_stable@<X0>(
        __int64 result@<X0>,
        unsigned int a2@<W1>,
        int a3@<W2>,
        __int64 a4@<X8>)
{
  __int64 v6; // x21
  __int64 v7; // x22
  unsigned int *v8; // x8
  unsigned int *v9; // x25
  unsigned int v10; // t1
  __int64 v11; // x26
  char *v12; // x8
  size_t v13; // x2

  *(_QWORD *)a4 = *(_QWORD *)&dword_10066A910[4 * a2];
  *(_DWORD *)(a4 + 8) = 0;
  *(_QWORD *)(a4 + 16) = -1;
  if ( (a2 & 0x80000000) != 0 )
    sub_100526BD8();
  if ( a3 != 2 && a2 <= 0x62 )
  {
    v6 = result;
    v7 = (int)a2 - 99LL;
    v8 = &dword_10066A910[4 * a2 + 2];
    v9 = v8;
    do
    {
      v10 = *v9;
      v9 += 4;
      if ( v10 != a2 )
        break;
      v11 = *((_QWORD *)v8 - 1);
      v12 = (char *)&unk_1007FF3D8 + 72 * v11;
      v13 = *((_QWORD *)v12 + 6);
      if ( v13 == *(_QWORD *)(v6 + 24) )
      {
        if ( !v13 || (result = memcmp(*((const void **)v12 + 5), *(const void **)(v6 + 8), v13), !(_DWORD)result) )
        {
          *(_QWORD *)a4 = v11;
          *(_DWORD *)(a4 + 8) = 1;
          return result;
        }
      }
      v8 = v9;
    }
    while ( !__CFADD__(v7++, 1) );
  }
  return result;
}
