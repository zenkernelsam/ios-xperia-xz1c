// _MMDB_open @ 0x10024264c
__int64 __fastcall MMDB_open(const char *a1, int a2, __int64 a3)
{
  __int64 v6; // x20
  size_t v7; // x24
  char *v8; // x0
  const char *v9; // x23
  int v10; // w8
  int v11; // w0
  int v12; // w22
  __int64 v13; // x21
  int v14; // w23
  __int64 v15; // x9
  unsigned __int64 v16; // x8
  int v17; // w20
  int v18; // w20
  off_t st_size; // x23
  void *v21; // x0
  unsigned __int64 v22; // x9
  unsigned __int64 v23; // x22
  unsigned __int64 v24; // x12
  __int64 v25; // x13
  __int64 *v26; // x14
  __int64 v27; // x15
  __int64 v28; // x14
  int v30; // w8
  __int64 v31; // x0
  int v32; // w8
  __int16 v33; // w9
  __int64 v34; // x8
  __int64 v35; // x9
  stat *v36; // [xsp+0h] [xbp-120h] BYREF
  int v37; // [xsp+8h] [xbp-118h]
  stat v38; // [xsp+10h] [xbp-110h] BYREF
  _QWORD v39[2]; // [xsp+A0h] [xbp-80h] BYREF
  _BYTE v40[8]; // [xsp+B0h] [xbp-70h] BYREF
  int v41; // [xsp+B8h] [xbp-68h]
  int v42; // [xsp+D4h] [xbp-4Ch]

  *(_QWORD *)(a3 + 88) = 0;
  v6 = a3 + 88;
  *(_QWORD *)(a3 + 128) = 0;
  *(_QWORD *)(a3 + 24) = 0;
  *(_QWORD *)(a3 + 32) = 0;
  *(_QWORD *)(a3 + 96) = 0;
  v7 = strlen(a1);
  v8 = (char *)malloc(v7 + 1);
  if ( !v8 )
  {
    *(_QWORD *)(a3 + 8) = 0;
    v13 = 5;
    goto LABEL_15;
  }
  v9 = v8;
  memcpy(v8, a1, v7 + 1);
  *(_QWORD *)(a3 + 8) = v9;
  if ( (a2 & 7) != 0 )
    v10 = a2;
  else
    v10 = a2 + 1;
  *(_DWORD *)a3 = v10;
  v11 = open(v9, 0);
  if ( v11 < 0 )
  {
    v17 = *__error();
    *__error() = v17;
    v13 = 1;
    goto LABEL_15;
  }
  v12 = v11;
  if ( fstat(v11, &v38) )
  {
    v13 = 1;
  }
  else
  {
    st_size = v38.st_size;
    if ( v38.st_size < 0 )
    {
      v13 = 5;
    }
    else
    {
      v21 = mmap(0, v38.st_size, 1, 1, v12, 0);
      if ( v21 == (void *)-1LL )
      {
        if ( *__error() == 12 )
          v13 = 5;
        else
          v13 = 4;
      }
      else
      {
        v13 = 0;
        *(_QWORD *)(a3 + 16) = st_size;
        *(_QWORD *)(a3 + 24) = v21;
      }
    }
  }
  v14 = *__error();
  close(v12);
  *__error() = v14;
  if ( (_DWORD)v13 )
    goto LABEL_15;
  v15 = *(_QWORD *)(a3 + 16);
  v16 = 0x20000;
  if ( v15 < 0x20000 )
    v16 = *(_QWORD *)(a3 + 16);
  if ( v16 >= 0xE )
  {
    v22 = *(_QWORD *)(a3 + 24) + v15 - v16;
    v23 = v22;
    do
    {
      v24 = v23 + v16 - 14;
      if ( v24 < v23 )
        break;
      v25 = 0;
      while ( 1 )
      {
        v26 = (__int64 *)(v23 + v25);
        if ( *(unsigned __int8 *)(v23 + v25) == 171 )
        {
          v27 = *v26;
          v28 = *(__int64 *)((char *)v26 + 6);
          if ( v27 == 0x694D78614DEFCDABLL && v28 == 0x6D6F632E646E694DLL )
            break;
        }
        ++v25;
        if ( v23 + v25 > v24 )
          goto LABEL_31;
      }
      v16 = v16 - v25 - 14;
      v23 += v25 + 14;
    }
    while ( v16 > 0xD );
LABEL_31:
    v13 = 3;
    if ( v23 == v22 )
      goto LABEL_15;
    if ( !v23 )
      goto LABEL_15;
    *(_QWORD *)(a3 + 48) = v23;
    *(_QWORD *)(a3 + 56) = v16;
    memset(&v38.st_mtimespec, 0, 96);
    memset(&v38, 0, 32);
    v38.st_atimespec.tv_sec = v23;
    v38.st_atimespec.tv_nsec = v16;
    v36 = &v38;
    v37 = 0;
    v39[0] = "node_count";
    v39[1] = 0;
    v13 = MMDB_aget_value(&v36, v40, v39);
    if ( (_DWORD)v13 )
      goto LABEL_15;
    if ( v42 == 6 )
    {
      v30 = v41;
      *(_DWORD *)(a3 + 80) = v41;
      if ( v30 )
      {
        v31 = sub_1002434B0(&v36, "record_size", a3 + 84);
        if ( (_DWORD)v31 )
        {
LABEL_37:
          v13 = v31;
          goto LABEL_15;
        }
        if ( (unsigned int)(unsigned __int16)((*(_WORD *)(a3 + 84) >> 2) | (*(_WORD *)(a3 + 84) << 14)) - 6 < 3 )
        {
          v31 = sub_1002434B0(&v36, "ip_version", a3 + 86);
          if ( (_DWORD)v31 )
            goto LABEL_37;
          if ( (*(unsigned __int16 *)(a3 + 86) | 2) != 6 )
            goto LABEL_12;
          v31 = sub_100243534(&v36, v6);
          if ( (_DWORD)v31 )
            goto LABEL_37;
          v31 = sub_1002435D0(a3, &v38, &v36);
          if ( (_DWORD)v31 )
            goto LABEL_37;
          v31 = sub_1002434B0(&v36, "binary_format_major_version", a3 + 112);
          if ( (_DWORD)v31 )
            goto LABEL_37;
          if ( !*(_WORD *)(a3 + 112) )
            goto LABEL_12;
          v31 = sub_1002434B0(&v36, "binary_format_minor_version", a3 + 114);
          if ( (_DWORD)v31 )
            goto LABEL_37;
          v31 = sub_1002436FC(&v36, a3 + 120);
          if ( (_DWORD)v31 )
            goto LABEL_37;
          if ( !*(_QWORD *)(a3 + 120) )
            goto LABEL_12;
          v31 = sub_100243788(a3, &v38, &v36);
          if ( (_DWORD)v31 )
            goto LABEL_37;
          v32 = *(unsigned __int16 *)(a3 + 84) >> 2;
          *(_WORD *)(a3 + 64) = *(_WORD *)(a3 + 84) >> 2;
          if ( *(_WORD *)(a3 + 86) == 4 )
            v33 = 32;
          else
            v33 = 128;
          *(_WORD *)(a3 + 66) = v33;
          if ( *(_WORD *)(a3 + 112) == 2 )
          {
            v34 = (unsigned int)(*(_DWORD *)(a3 + 80) * v32);
            v35 = *(_QWORD *)(a3 + 16);
            *(_QWORD *)(a3 + 32) = *(_QWORD *)(a3 + 24) + v34 + 16;
            if ( v34 + 16 <= (unsigned __int64)(unsigned int)v35 )
            {
              v13 = 0;
              *(_QWORD *)(a3 + 40) = v35 - v34 - 16;
              *(_QWORD *)(a3 + 48) = v23;
              *(_DWORD *)(a3 + 72) = 0;
              *(_WORD *)(a3 + 68) = 0;
              return v13;
            }
            goto LABEL_12;
          }
LABEL_60:
          v13 = 6;
          goto LABEL_15;
        }
        if ( (*(_WORD *)(a3 + 84) >> 2) | (unsigned __int16)(*(_WORD *)(a3 + 84) << 14) )
          goto LABEL_60;
      }
    }
  }
LABEL_12:
  v13 = 3;
LABEL_15:
  v18 = *__error();
  MMDB_close_0(a3);
  *__error() = v18;
  return v13;
}
