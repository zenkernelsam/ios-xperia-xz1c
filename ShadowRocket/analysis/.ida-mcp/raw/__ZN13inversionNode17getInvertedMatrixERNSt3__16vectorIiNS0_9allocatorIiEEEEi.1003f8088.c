// __ZN13inversionNode17getInvertedMatrixERNSt3__16vectorIiNS0_9allocatorIiEEEEi @ 0x1003f8088
void __usercall inversionNode::getInvertedMatrix(__int64 a1@<X0>, __int64 a2@<X1>, int a3@<W2>, __int64 a4@<X8>)
{
  __int128 v5; // q0
  std::__shared_weak_count *v6; // x19
  unsigned __int64 *v7; // x8
  unsigned __int64 v8; // x9
  __int64 v9; // x21
  unsigned __int64 *p_shared_owners; // x8
  unsigned __int64 v11; // x9
  void *__p; // [xsp+8h] [xbp-48h] BYREF
  void *v13; // [xsp+10h] [xbp-40h]
  __int64 v14; // [xsp+18h] [xbp-38h]
  __int128 v15; // [xsp+20h] [xbp-30h]

  v5 = *(_OWORD *)(*(_QWORD *)(a1 + 32) + 16LL * (**(_DWORD **)a2 - a3));
  v15 = v5;
  v6 = (std::__shared_weak_count *)*((_QWORD *)&v5 + 1);
  if ( *((_QWORD *)&v5 + 1) )
  {
    v7 = (unsigned __int64 *)(*((_QWORD *)&v5 + 1) + 8LL);
    do
      v8 = __ldxr(v7);
    while ( __stxr(v8 + 1, v7) );
  }
  v9 = v5;
  if ( !(_QWORD)v5 )
  {
    *(_OWORD *)a4 = 0u;
    *(_OWORD *)(a4 + 16) = 0u;
    goto LABEL_10;
  }
  if ( *(_QWORD *)(a2 + 8) - *(_QWORD *)a2 >= 5u )
  {
    __p = 0;
    v13 = 0;
    v14 = 0;
    sub_1003F863C(&__p);
    inversionNode::getInvertedMatrix(v9);
    if ( __p )
    {
      v13 = __p;
      operator delete(__p);
      if ( !v6 )
        return;
      goto LABEL_13;
    }
LABEL_10:
    if ( !v6 )
      return;
    goto LABEL_13;
  }
  *(_QWORD *)a4 = 0;
  *(_QWORD *)(a4 + 8) = 0;
  *(_QWORD *)(a4 + 16) = 0;
  sub_1003F570C(a4);
  *(_QWORD *)(a4 + 24) = *(_QWORD *)(v9 + 24);
  if ( !v6 )
    return;
LABEL_13:
  p_shared_owners = (unsigned __int64 *)&v6->__shared_owners_;
  do
    v11 = __ldaxr(p_shared_owners);
  while ( __stlxr(v11 - 1, p_shared_owners) );
  if ( !v11 )
  {
    ((void (__fastcall *)(std::__shared_weak_count *))v6->__on_zero_shared)(v6);
    std::__shared_weak_count::__release_weak(v6);
  }
}
