// __ZN11ReedSolomon11ReconstructERNSt3__16vectorINS0_10shared_ptrINS1_IhNS0_9allocatorIhEEEEEENS3_IS6_EEEE @ 0x1003f99e4
void __fastcall ReedSolomon::Reconstruct(int *a1, __int64 *a2)
{
  __int64 *v4; // x8
  __int64 v5; // x9
  __int64 v6; // x10
  int v7; // w9
  int v8; // w10
  __int64 v9; // x11
  __int64 v10; // t1
  __int64 v11; // x1
  int v12; // w21
  int v13; // w8
  _QWORD *v14; // x1
  int begin; // w8
  bool v16; // zf
  _BYTE *v17; // x9
  int *v18; // x11
  unsigned __int64 v19; // x8
  __int64 v20; // x10
  __int64 v21; // x9
  void *v22; // x8
  int v23; // w8
  __int64 v24; // x23
  int v25; // w21
  std::__shared_weak_count *v26; // x22
  unsigned __int64 *p_shared_owners; // x8
  unsigned __int64 v28; // x9
  __int64 v29; // x23
  int v30; // w8
  int v31; // w21
  std::__shared_weak_count *v32; // x22
  unsigned __int64 *v33; // x8
  unsigned __int64 v34; // x9
  void *v35; // x20
  std::runtime_error *exception; // x20
  std::runtime_error *v37; // x20
  __int128 *v38; // [xsp+0h] [xbp-F0h] BYREF
  std::__shared_weak_count *v39; // [xsp+8h] [xbp-E8h]
  __int128 v40; // [xsp+10h] [xbp-E0h] BYREF
  void *v41; // [xsp+20h] [xbp-D0h]
  __int64 v42; // [xsp+28h] [xbp-C8h]
  matrix v43; // [xsp+30h] [xbp-C0h] BYREF
  matrix v44; // [xsp+50h] [xbp-A0h] BYREF
  void *__p; // [xsp+70h] [xbp-80h] BYREF
  void *v46; // [xsp+78h] [xbp-78h]
  __int64 v47; // [xsp+80h] [xbp-70h]
  int *v48; // [xsp+88h] [xbp-68h] BYREF
  int *v49; // [xsp+90h] [xbp-60h]
  _QWORD v50[3]; // [xsp+A0h] [xbp-50h] BYREF
  int v51; // [xsp+B8h] [xbp-38h] BYREF
  char v52; // [xsp+BFh] [xbp-31h] BYREF

  if ( a1[2] != (a2[1] - *a2) >> 4 )
    goto LABEL_72;
  ReedSolomon::checkShards((__int64)a1, a2, 1);
  v4 = (__int64 *)*a2;
  v5 = a2[1] - *a2;
  if ( v5 )
  {
    v5 >>= 4;
    if ( (unsigned __int64)v5 <= 1 )
      v5 = 1;
    v6 = *a2;
    while ( !*(_QWORD *)v6 )
    {
      v6 += 16;
      if ( !--v5 )
        goto LABEL_10;
    }
    LODWORD(v5) = *(_DWORD *)(*(_QWORD *)v6 + 8LL) - **(_DWORD **)v6;
  }
LABEL_10:
  v51 = v5;
  v7 = a1[2];
  if ( v7 < 1 )
  {
    v8 = 0;
  }
  else
  {
    v8 = 0;
    v9 = (unsigned int)a1[2];
    do
    {
      v10 = *v4;
      v4 += 2;
      if ( v10 )
        ++v8;
      --v9;
    }
    while ( v9 );
  }
  if ( v8 != v7 )
  {
    if ( v8 >= *a1 )
    {
      sub_1003F5D54(v50);
      v11 = *a1;
      LODWORD(v44.data.__begin_) = 0;
      sub_1003FA104(&v48, v11, &v44);
      __p = 0;
      v46 = 0;
      v47 = 0;
      LODWORD(v44.data.__begin_) = 0;
      if ( a1[2] >= 1 )
      {
        v12 = 0;
        v13 = 0;
        do
        {
          if ( v12 >= *a1 )
            break;
          v14 = (_QWORD *)(*a2 + 16LL * v13);
          if ( *v14 )
          {
            sub_1003F5220(v50[0] + 16LL * v12, v14);
            begin = (int)v44.data.__begin_;
            v48[v12++] = (int)v44.data.__begin_;
          }
          else
          {
            sub_1003FA028(&__p, &v44);
            begin = (int)v44.data.__begin_;
          }
          v13 = begin + 1;
          LODWORD(v44.data.__begin_) = v13;
        }
        while ( v13 < a1[2] );
      }
      inversionTree::GetInvertedMatrix((__int64)(a1 + 12), &__p, &v44);
      if ( v44.rows )
        v16 = v44.cols == 0;
      else
        v16 = 1;
      if ( v16 )
      {
        matrix::newMatrix((matrix *)(unsigned int)*a1, *a1, (__int64)&v43);
        v18 = v48;
        v17 = v49;
        if ( v49 != v48 )
        {
          v19 = 0;
          LODWORD(v20) = *a1;
          do
          {
            if ( (int)v20 >= 1 )
            {
              v21 = 0;
              do
              {
                *(_BYTE *)(**((_QWORD **)v43.data.__begin_ + 2 * v19) + v21) = *(_BYTE *)(**(_QWORD **)(*((_QWORD *)a1 + 2) + 16LL * v48[v19])
                                                                                        + v21);
                ++v21;
                v20 = *a1;
              }
              while ( v21 < v20 );
              v18 = v48;
              v17 = v49;
            }
            ++v19;
          }
          while ( v19 < (v17 - (_BYTE *)v18) >> 2 );
        }
        matrix::Invert(&v43, (__int64)&v40);
        sub_100171190(&v44);
        *(_OWORD *)&v44.data.__begin_ = v40;
        v22 = v41;
        v41 = 0;
        v40 = 0u;
        v44.data.var0.__cap_ = v22;
        *(_QWORD *)&v44.rows = v42;
        v38 = &v40;
        sub_100171244(&v38);
        if ( !v44.rows || !v44.cols )
        {
          exception = (std::runtime_error *)__cxa_allocate_exception(0x10u);
          std::runtime_error::runtime_error(exception, "cannot get matrix invert");
          __cxa_throw(
            exception,
            (struct type_info *)&`typeinfo for'std::runtime_error,
            (void (__fastcall *)(void *))&std::runtime_error::~runtime_error);
        }
        if ( (unsigned int)inversionTree::InsertInvertedMatrix((__int64)(a1 + 12), &__p, &v44, (unsigned int)a1[2]) )
        {
          v37 = (std::runtime_error *)__cxa_allocate_exception(0x10u);
          std::runtime_error::runtime_error(v37, "cannot insert matrix invert");
          __cxa_throw(
            v37,
            (struct type_info *)&`typeinfo for'std::runtime_error,
            (void (__fastcall *)(void *))&std::runtime_error::~runtime_error);
        }
        *(_QWORD *)&v40 = &v43;
        sub_100171244(&v40);
      }
      sub_1003F5D54(&v43);
      sub_1003F5D54(&v40);
      v23 = *a1;
      if ( *a1 < 1 )
      {
        v25 = 0;
      }
      else
      {
        v24 = 0;
        v25 = 0;
        do
        {
          if ( !*(_QWORD *)(*a2 + 16 * v24) )
          {
            sub_1003F908C(&v38, &v52, &v51);
            sub_100171328(*a2 + 16 * v24, &v38);
            v26 = v39;
            if ( v39 )
            {
              p_shared_owners = (unsigned __int64 *)&v39->__shared_owners_;
              do
                v28 = __ldaxr(p_shared_owners);
              while ( __stlxr(v28 - 1, p_shared_owners) );
              if ( !v28 )
              {
                ((void (__fastcall *)(std::__shared_weak_count *))v26->__on_zero_shared)(v26);
                std::__shared_weak_count::__release_weak(v26);
              }
            }
            sub_1003F5220((char *)v43.data.__begin_ + 16 * v25, *a2 + 16 * v24);
            sub_1003F5220(v40 + 16LL * v25++, (char *)v44.data.__begin_ + 16 * v24);
            v23 = *a1;
          }
          ++v24;
        }
        while ( v24 < v23 );
      }
      ReedSolomon::codeSomeShards(a1, &v40, v50, &v43, v25);
      v29 = *a1;
      v30 = a1[2];
      if ( (int)v29 >= v30 )
      {
        v31 = 0;
      }
      else
      {
        v31 = 0;
        do
        {
          if ( !*(_QWORD *)(*a2 + 16 * v29) )
          {
            sub_1003F908C(&v38, &v52, &v51);
            sub_100171328(*a2 + 16 * v29, &v38);
            v32 = v39;
            if ( v39 )
            {
              v33 = (unsigned __int64 *)&v39->__shared_owners_;
              do
                v34 = __ldaxr(v33);
              while ( __stlxr(v34 - 1, v33) );
              if ( !v34 )
              {
                ((void (__fastcall *)(std::__shared_weak_count *))v32->__on_zero_shared)(v32);
                std::__shared_weak_count::__release_weak(v32);
              }
            }
            sub_1003F5220((char *)v43.data.__begin_ + 16 * v31, *a2 + 16 * v29);
            sub_1003F5220(v40 + 16LL * v31++, *((_QWORD *)a1 + 13) + 16 * (v29 - *a1));
            v30 = a1[2];
          }
          ++v29;
        }
        while ( v29 < v30 );
      }
      ReedSolomon::codeSomeShards(a1, &v40, a2, &v43, v31);
      v38 = &v40;
      sub_100171244(&v38);
      *(_QWORD *)&v40 = &v43;
      sub_100171244(&v40);
      v43.data.__begin_ = &v44;
      sub_100171244(&v43);
      if ( __p )
      {
        v46 = __p;
        operator delete(__p);
      }
      if ( v48 )
      {
        v49 = v48;
        operator delete(v48);
      }
      v44.data.__begin_ = v50;
      sub_100171244(&v44);
      return;
    }
LABEL_72:
    v35 = __cxa_allocate_exception(0x10u);
    sub_1003F4998(v35, "too few shards given");
    __cxa_throw(
      v35,
      (struct type_info *)&`typeinfo for'std::invalid_argument,
      (void (__fastcall *)(void *))&std::invalid_argument::~invalid_argument);
  }
}
