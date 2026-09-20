// _nghttp2_session_open_stream @ 0x10045996c size=0x1ac
__int64 __fastcall nghttp2_session_open_stream(__int64 a1, __int64 a2, int a3, __int64 a4, __int64 a5)
{
  __int64 v10; // x0
  int v11; // w24
  __int64 v12; // x19
  __int64 v13; // x0
  __int64 v14; // x8

  v10 = nghttp2_map_find(a1, a2);
  v11 = *(_BYTE *)(a1 + 2724) & 0x40 | a3;
  if ( v10 )
  {
    v12 = v10;
    if ( *(_DWORD *)v10 != 5 )
      sub_100525238();
    if ( (_DWORD)a4 == 5 )
      sub_100525260();
    --*(_QWORD *)(a1 + 2544);
    *(_BYTE *)(v10 + 116) = v11 | ((_DWORD)a4 == 4);
    *(_DWORD *)v10 = a4;
    *(_QWORD *)(v10 + 56) = a5;
  }
  else
  {
    v13 = nghttp2_mem_malloc(a1 + 2376, 128);
    v12 = v13;
    if ( !v13 )
      return v12;
    nghttp2_stream_init(
      v13,
      a2,
      v11 | (unsigned int)((_DWORD)a4 == 4),
      a4,
      *(unsigned int *)(a1 + 2672),
      *(unsigned int *)(a1 + 2704),
      a5);
    v14 = *(_QWORD *)(a1 + 2496);
    *(_QWORD *)(a1 + 2496) = v14 + 1;
    *(_QWORD *)(v12 + 40) = v14;
    if ( (unsigned int)nghttp2_map_insert(a1, a2, v12) )
    {
      nghttp2_stream_free(v12);
      nghttp2_mem_free(a1 + 2376, v12);
      return 0;
    }
  }
  if ( (_DWORD)a4 == 5 )
  {
    ++*(_QWORD *)(a1 + 2544);
  }
  else if ( (_DWORD)a4 == 4 )
  {
    if ( (_DWORD)a2 && (((*(_BYTE *)(a1 + 2739) == 0) ^ (unsigned int)a2) & 1) == 0 )
    {
      nghttp2_stream_shutdown(v12, 1);
    }
    else
    {
      nghttp2_stream_shutdown(v12, 2);
      ++*(_QWORD *)(a1 + 2520);
    }
  }
  else if ( (_DWORD)a2 && (((*(_BYTE *)(a1 + 2739) == 0) ^ (unsigned int)a2) & 1) == 0 )
  {
    ++*(_QWORD *)(a1 + 2504);
  }
  else
  {
    ++*(_QWORD *)(a1 + 2512);
  }
  return v12;
}