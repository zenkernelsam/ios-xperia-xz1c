// __ZN13inversionNode20insertInvertedMatrixERNSt3__16vectorIiNS0_9allocatorIiEEEER6matrixii @ 0x1003f8254
void __fastcall inversionNode::insertInvertedMatrix(__int64 a1, int **a2, __int64 a3, __int64 a4, int a5)
{
  int v9; // w24
  int v10; // w25
  __int128 v11; // q0
  std::__shared_weak_count *v12; // x23
  unsigned __int64 *v13; // x8
  unsigned __int64 v14; // x9
  char *v15; // x0
  unsigned __int64 *p_shared_owners; // x8
  unsigned __int64 v17; // x9
  std::__shared_weak_count *v18; // x23
  unsigned __int64 *v19; // x8
  unsigned __int64 v20; // x9
  __int64 v21; // x20
  std::__shared_weak_count *v22; // x19
  unsigned __int64 *v23; // x8
  unsigned __int64 v24; // x9
  void *__p; // [xsp+8h] [xbp-68h] BYREF
  std::__shared_weak_count *v26; // [xsp+10h] [xbp-60h]
  __int64 v27; // [xsp+18h] [xbp-58h]
  __int128 v28; // [xsp+20h] [xbp-50h] BYREF

  v9 = **a2;
  v10 = v9 - a5;
  v11 = *(_OWORD *)(*(_QWORD *)(a1 + 32) + 16LL * (v9 - a5));
  v28 = v11;
  v12 = (std::__shared_weak_count *)*((_QWORD *)&v11 + 1);
  if ( *((_QWORD *)&v11 + 1) )
  {
    v13 = (unsigned __int64 *)(*((_QWORD *)&v11 + 1) + 8LL);
    do
      v14 = __ldxr(v13);
    while ( __stxr(v14 + 1, v13) );
  }
  if ( !(_QWORD)v11 )
  {
    v15 = (char *)operator new(0x50u);
    *((_QWORD *)v15 + 2) = 0;
    *(_QWORD *)v15 = off_1007311B8;
    *((_QWORD *)v15 + 1) = 0;
    *(_OWORD *)(v15 + 40) = 0u;
    *(_OWORD *)(v15 + 56) = 0u;
    *((_QWORD *)v15 + 9) = 0;
    *(_OWORD *)(v15 + 24) = 0u;
    *(_QWORD *)&v28 = v15 + 24;
    *((_QWORD *)&v28 + 1) = v15;
    if ( v12 )
    {
      p_shared_owners = (unsigned __int64 *)&v12->__shared_owners_;
      do
        v17 = __ldaxr(p_shared_owners);
      while ( __stlxr(v17 - 1, p_shared_owners) );
      if ( !v17 )
      {
        ((void (__fastcall *)(std::__shared_weak_count *))v12->__on_zero_shared)(v12);
        std::__shared_weak_count::__release_weak(v12);
      }
    }
    __p = 0;
    v26 = 0;
    sub_10016C660(v28 + 32, (int)a4 - v9, &__p);
    v18 = v26;
    if ( v26 )
    {
      v19 = (unsigned __int64 *)&v26->__shared_owners_;
      do
        v20 = __ldaxr(v19);
      while ( __stlxr(v20 - 1, v19) );
      if ( !v20 )
      {
        ((void (__fastcall *)(std::__shared_weak_count *))v18->__on_zero_shared)(v18);
        std::__shared_weak_count::__release_weak(v18);
      }
    }
    sub_1003F5220(*(_QWORD *)(a1 + 32) + 16LL * v10, &v28);
  }
  if ( (unsigned __int64)((char *)a2[1] - (char *)*a2) < 5 )
  {
    v21 = v28;
    if ( (_QWORD)v28 != a3 )
      sub_1003F84A8(v28);
    *(_QWORD *)(v21 + 24) = *(_QWORD *)(a3 + 24);
  }
  else
  {
    __p = 0;
    v26 = 0;
    v27 = 0;
    sub_1003F863C(&__p);
    inversionNode::insertInvertedMatrix(v28, &__p, a3, a4, (unsigned int)(v9 + 1));
    if ( __p )
    {
      v26 = (std::__shared_weak_count *)__p;
      operator delete(__p);
    }
  }
  v22 = (std::__shared_weak_count *)*((_QWORD *)&v28 + 1);
  if ( *((_QWORD *)&v28 + 1) )
  {
    v23 = (unsigned __int64 *)(*((_QWORD *)&v28 + 1) + 8LL);
    do
      v24 = __ldaxr(v23);
    while ( __stlxr(v24 - 1, v23) );
    if ( !v24 )
    {
      ((void (__fastcall *)(std::__shared_weak_count *))v22->__on_zero_shared)(v22);
      std::__shared_weak_count::__release_weak(v22);
    }
  }
}
