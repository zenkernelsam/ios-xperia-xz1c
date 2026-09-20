// _trie_load @ 0x1004c0f94
__int64 __fastcall trie_load(__int64 *a1, char *a2)
{
  __int64 v4; // x21
  void *v5; // x0
  __int64 result; // x0
  int v7; // w20
  size_t st_size; // x1
  char *v9; // x1
  int stream; // w19
  char __s1[4]; // [xsp+Ch] [xbp-394h] BYREF
  stat v12; // [xsp+10h] [xbp-390h] BYREF
  _QWORD v13[16]; // [xsp+A0h] [xbp-300h] BYREF
  __int64 v14; // [xsp+120h] [xbp-280h]
  _QWORD v15[2]; // [xsp+128h] [xbp-278h] BYREF
  _BYTE v16[408]; // [xsp+138h] [xbp-268h] BYREF
  std::ios_base v17; // [xsp+2D0h] [xbp-D0h] BYREF
  __int64 v18; // [xsp+358h] [xbp-48h]
  int v19; // [xsp+360h] [xbp-40h]

  v4 = *a1;
  v5 = *(void **)(*a1 + 40);
  if ( v5 )
  {
    munmap(v5, *(_QWORD *)(v4 + 48));
    *(_QWORD *)(v4 + 40) = 0;
  }
  result = stat(a2, &v12);
  if ( (_DWORD)result != -1 )
  {
    if ( *((_DWORD *)a1 + 4) )
    {
      v7 = open(a2, 0);
      if ( v7 == -1 )
        return 0xFFFFFFFFLL;
      st_size = v12.st_size;
      *(_QWORD *)(v4 + 48) = v12.st_size;
      *(_QWORD *)(v4 + 40) = mmap(0, st_size, 1, 2, v7, 0);
      close(v7);
      v9 = *(char **)(v4 + 40);
      if ( v9 == (char *)-1LL )
      {
        *(_QWORD *)(v4 + 40) = 0;
        return 0xFFFFFFFFLL;
      }
      if ( (unsigned int)trie_load_string(a1, v9, *(_QWORD *)(v4 + 48)) )
      {
        munmap(*(void **)(v4 + 40), *(_QWORD *)(v4 + 48));
        *(_QWORD *)(v4 + 40) = 0;
        return 0xFFFFFFFFLL;
      }
      return 0;
    }
    v17.__loc_ = 0;
    v17.__vftable = (std::ios_base_vtbl *)&off_100734A70;
    v15[0] = &off_100734A48;
    v15[1] = 0;
    std::ios_base::init(&v17, v16);
    v18 = 0;
    v19 = -1;
    v15[0] = off_1007349D8;
    v17.__vftable = (std::ios_base_vtbl *)off_100734A00;
    sub_1004C3EA8(v16);
    if ( !sub_1004C3D78((int)v16, a2) )
      std::ios_base::clear(
        (std::ios_base *)((char *)v15 + *(_QWORD *)(v15[0] - 24LL)),
        *(_DWORD *)&v16[*(_QWORD *)(v15[0] - 24LL) + 16] | 4);
    if ( (v16[*(_QWORD *)(v15[0] - 24LL) + 16] & 5) == 0 )
    {
      std::istream::tellg(v13, v15);
      std::istream::read(v15, __s1, 4);
      if ( (v16[*(_QWORD *)(v15[0] - 24LL) + 16] & 5) == 0 )
      {
        std::istream::seekg(v15, v14, 0);
        stream = trie_load_stream((int)a1, __s1);
        if ( !sub_1004C2788(v16) )
          std::ios_base::clear(
            (std::ios_base *)((char *)v15 + *(_QWORD *)(v15[0] - 24LL)),
            *(_DWORD *)&v16[*(_QWORD *)(v15[0] - 24LL) + 16] | 4);
        v15[0] = off_1007349D8;
        v17.__vftable = (std::ios_base_vtbl *)off_100734A00;
        sub_1004C26FC(v16);
        std::istream::~istream(v15, off_100734A18);
        std::ios::~ios(&v17);
        if ( stream )
          return 0xFFFFFFFFLL;
        return 0;
      }
      std::istream::seekg(v15, v14, 0);
    }
    v15[0] = off_1007349D8;
    v17.__vftable = (std::ios_base_vtbl *)off_100734A00;
    sub_1004C26FC(v16);
    std::istream::~istream(v15, off_100734A18);
    std::ios::~ios(&v17);
    return 0xFFFFFFFFLL;
  }
  return result;
}
