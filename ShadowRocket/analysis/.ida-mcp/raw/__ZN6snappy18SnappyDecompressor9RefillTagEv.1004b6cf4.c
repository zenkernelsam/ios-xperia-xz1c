// __ZN6snappy18SnappyDecompressor9RefillTagEv @ 0x1004b6cf4
__int64 __fastcall snappy::SnappyDecompressor::RefillTag(snappy::SnappyDecompressor *this)
{
  unsigned __int8 *v2; // x1
  unsigned __int8 *v3; // x8
  __int64 v4; // x0
  __int64 v5; // x8
  unsigned __int64 v6; // x9
  unsigned __int64 v7; // x22
  unsigned int v8; // w23
  char *v9; // x20
  const void *v10; // x0
  size_t v11; // x21
  __int64 v12; // x0
  char *v13; // x8
  __int64 v15; // [xsp+8h] [xbp-38h] BYREF

  v2 = (unsigned __int8 *)*((_QWORD *)this + 1);
  v3 = (unsigned __int8 *)*((_QWORD *)this + 2);
  if ( v2 == v3 )
  {
    (*(void (**)(void))(**(_QWORD **)this + 32LL))();
    v4 = (*(__int64 (__fastcall **)(_QWORD, __int64 *))(**(_QWORD **)this + 24LL))(*(_QWORD *)this, &v15);
    v5 = v15;
    *((_DWORD *)this + 6) = v15;
    *((_BYTE *)this + 28) = v5 == 0;
    if ( !v5 )
      return 0;
    v2 = (unsigned __int8 *)v4;
    v3 = (unsigned __int8 *)(v4 + v5);
    *((_QWORD *)this + 2) = v3;
  }
  if ( v2 >= v3 )
    sub_10052C55C();
  v6 = (unsigned __int64)word_100671E00[*v2] >> 11;
  v7 = v6 + 1;
  v8 = (_DWORD)v3 - (_DWORD)v2;
  if ( (int)v3 - (int)v2 < (unsigned int)(v6 + 1) )
  {
    v9 = (char *)this + 29;
    memmove((char *)this + 29, v2, v8);
    (*(void (__fastcall **)(_QWORD, _QWORD))(**(_QWORD **)this + 32LL))(*(_QWORD *)this, *((unsigned int *)this + 6));
    *((_DWORD *)this + 6) = 0;
    while ( 1 )
    {
      v10 = (const void *)(*(__int64 (__fastcall **)(_QWORD, __int64 *))(**(_QWORD **)this + 24LL))(
                            *(_QWORD *)this,
                            &v15);
      if ( !v15 )
        return 0;
      if ( (unsigned int)v7 - v8 >= (unsigned int)v15 )
        v11 = (unsigned int)v15;
      else
        v11 = (unsigned int)v7 - v8;
      memcpy(&v9[v8], v10, v11);
      v8 += v11;
      v12 = (*(__int64 (__fastcall **)(_QWORD, size_t))(**(_QWORD **)this + 32LL))(*(_QWORD *)this, v11);
      if ( v8 >= (unsigned int)v7 )
      {
        if ( v8 != (_DWORD)v7 )
          sub_10052C584(v12);
        v13 = &v9[v7];
        goto LABEL_17;
      }
    }
  }
  if ( v8 > 4 )
  {
    *((_QWORD *)this + 1) = v2;
  }
  else
  {
    v9 = (char *)this + 29;
    memmove((char *)this + 29, v2, v8 & 7);
    (*(void (__fastcall **)(_QWORD, _QWORD))(**(_QWORD **)this + 32LL))(*(_QWORD *)this, *((unsigned int *)this + 6));
    *((_DWORD *)this + 6) = 0;
    v13 = (char *)this + (v8 & 7) + 29;
LABEL_17:
    *((_QWORD *)this + 1) = v9;
    *((_QWORD *)this + 2) = v13;
  }
  return 1;
}
