// _trie_store_if @ 0x1004c1378
__int64 __fastcall trie_store_if(__int64 *a1, char *a2, __int64 a3, int a4)
{
  __int64 v4; // x20
  __int64 v7; // x22
  std::string::size_type size; // x8
  char v10; // w21
  __int64 v11; // x0
  __int64 v12; // x20
  int v13; // w21
  __int64 v14; // x20
  int v15; // w19
  unsigned __int64 v16; // x23
  std::string::size_type v17; // x0
  std::string::size_type v18; // x21
  std::string::size_type v19; // x8
  std::string *p_p; // x9
  std::string::value_type *v21; // x9
  __int64 v22; // x0
  std::string::size_type v24; // x8
  int v25; // w8
  __int64 v26; // x0
  __int64 v27; // x20
  __int64 v28; // x0
  void *v29[2]; // [xsp+8h] [xbp-78h] BYREF
  char v30; // [xsp+1Fh] [xbp-61h]
  std::string __p; // [xsp+20h] [xbp-60h] BYREF
  __int64 v32; // [xsp+38h] [xbp-48h] BYREF
  char v33; // [xsp+47h] [xbp-39h] BYREF
  void **v34; // [xsp+48h] [xbp-38h] BYREF

  v32 = a3;
  v4 = 4294967292LL;
  if ( !a1 || !a2 )
    return v4;
  v7 = *a1;
  sub_1004C4074((int)&__p, a2);
  size = HIBYTE(__p.__r_.__value_.__r.__words[2]);
  if ( (__p.__r_.__value_.__r.__words[2] & 0x8000000000000000LL) != 0LL )
    size = __p.__r_.__value_.__l.__size_;
  if ( !size )
  {
    v4 = 0xFFFFFFFFLL;
    goto LABEL_10;
  }
  if ( a4 )
  {
    sub_1004C4118(v7 + 8, &__p, &__p, &v32);
LABEL_8:
    v4 = 0;
    goto LABEL_10;
  }
  v10 = v32;
  v11 = sub_1004C4414(v7 + 8, &__p);
  v12 = v11;
  if ( v7 + 16 == v11 )
  {
    v17 = std::string::find(&__p, 46, 0);
    if ( v17 != -1 )
    {
      v18 = v17;
      while ( 1 )
      {
        v19 = HIBYTE(__p.__r_.__value_.__r.__words[2]);
        if ( (__p.__r_.__value_.__r.__words[2] & 0x8000000000000000LL) == 0LL )
          p_p = &__p;
        else
          p_p = (std::string *)__p.__r_.__value_.__r.__words[0];
        v21 = &p_p->__r_.__value_.__s.__data_[v18 + 1];
        if ( (__p.__r_.__value_.__r.__words[2] & 0x8000000000000000LL) != 0LL )
          v19 = __p.__r_.__value_.__l.__size_;
        v29[0] = v21;
        v29[1] = (void *)(v19 + ~v18);
        v22 = sub_1004C4670(v7 + 8, v29);
        if ( v12 != v22 && ((*(_DWORD *)(v22 + 56) & 0xF) == 2 || (*(_DWORD *)(v22 + 56) & 4) != 0) )
          break;
        v18 = std::string::find(&__p, 46, v18 + 1);
        if ( v18 == -1 )
          goto LABEL_30;
      }
      v4 = 4294967293LL;
      goto LABEL_10;
    }
LABEL_30:
    v24 = HIBYTE(__p.__r_.__value_.__r.__words[2]);
    if ( (__p.__r_.__value_.__r.__words[2] & 0x8000000000000000LL) != 0LL )
      v24 = __p.__r_.__value_.__l.__size_;
    if ( v24 > a1[4] )
      a1[4] = v24;
    if ( a1[3] - 1 >= v24 )
      a1[3] = v24;
    sub_1004C4118(v7 + 8, &__p, &__p, &v32);
    goto LABEL_8;
  }
  v13 = v10 & 0xF;
  v14 = *(_QWORD *)(v11 + 56);
  v15 = (unsigned __int8)v14;
  if ( (unsigned __int8)v14 < 0x10u )
  {
    v16 = v14 & 0xFFFFFFFFFFFFFF00LL;
    goto LABEL_48;
  }
  v25 = v14 & 0xF;
  if ( v13 == v25 )
  {
    v4 = 4294967294LL;
    goto LABEL_10;
  }
  v15 = (1 << v25) & 0xF;
  switch ( v25 )
  {
    case 1:
      std::operator+<char>(v29, "@", &__p);
      v34 = v29;
      v26 = sub_1004C44A0(v7 + 8, v29, &unk_100673A57, &v34, &v33);
LABEL_45:
      *(_QWORD *)(v26 + 56) = v14;
      if ( v30 < 0 )
        operator delete(v29[0]);
      break;
    case 3:
      std::operator+<char>(v29, "%", &__p);
      v34 = v29;
      v26 = sub_1004C44A0(v7 + 8, v29, &unk_100673A57, &v34, &v33);
      goto LABEL_45;
    case 2:
      std::operator+<char>(v29, "$", &__p);
      v34 = v29;
      v26 = sub_1004C44A0(v7 + 8, v29, &unk_100673A57, &v34, &v33);
      goto LABEL_45;
  }
  v16 = 0;
LABEL_48:
  if ( ((1 << v13) & v15) != 0 )
  {
    v4 = 4294967291LL;
    goto LABEL_10;
  }
  switch ( v13 )
  {
    case 1:
      v27 = v32;
      std::operator+<char>(v29, "@", &__p);
      v34 = v29;
      v28 = sub_1004C44A0(v7 + 8, v29, &unk_100673A57, &v34, &v33);
LABEL_56:
      *(_QWORD *)(v28 + 56) = v27;
      if ( v30 < 0 )
        operator delete(v29[0]);
      break;
    case 3:
      v27 = v32;
      std::operator+<char>(v29, "%", &__p);
      v34 = v29;
      v28 = sub_1004C44A0(v7 + 8, v29, &unk_100673A57, &v34, &v33);
      goto LABEL_56;
    case 2:
      v27 = v32;
      std::operator+<char>(v29, "$", &__p);
      v34 = v29;
      v28 = sub_1004C44A0(v7 + 8, v29, &unk_100673A57, &v34, &v33);
      goto LABEL_56;
  }
  v29[0] = &__p;
  v4 = 0;
  *(_QWORD *)(sub_1004C4538(v7 + 8, &__p, &unk_100673A57, v29, &v34) + 56) = v16 | v15 | (1 << v13) & 0xFu;
LABEL_10:
  if ( SHIBYTE(__p.__r_.__value_.__r.__words[2]) < 0 )
    operator delete(__p.__r_.__value_.__l.__data_);
  return v4;
}
