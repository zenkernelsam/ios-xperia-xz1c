// __ZN13inversionTree16newInversionTreeEii @ 0x1003f7f30
__int64 __usercall inversionTree::newInversionTree@<X0>(inversionTree *this@<X0>, int a2@<W1>, __int64 a3@<X8>)
{
  int v5; // w1
  std::__shared_weak_count *v6; // x21
  unsigned __int64 *v7; // x8
  unsigned __int64 v8; // x9
  __int64 v9; // x8
  __int64 v10; // x9
  __int128 v12; // [xsp+0h] [xbp-50h] BYREF
  __int64 v13; // [xsp+10h] [xbp-40h]
  __int64 v14; // [xsp+18h] [xbp-38h]
  __int128 *v15; // [xsp+28h] [xbp-28h] BYREF

  *(_QWORD *)(a3 + 48) = 0;
  *(_OWORD *)a3 = 0u;
  *(_OWORD *)(a3 + 16) = 0u;
  *(_OWORD *)(a3 + 32) = 0u;
  v12 = 0u;
  sub_10016C660(a3 + 32, a2 + (int)this, &v12);
  v6 = (std::__shared_weak_count *)*((_QWORD *)&v12 + 1);
  if ( *((_QWORD *)&v12 + 1) )
  {
    v7 = (unsigned __int64 *)(*((_QWORD *)&v12 + 1) + 8LL);
    do
      v8 = __ldaxr(v7);
    while ( __stlxr(v8 - 1, v7) );
    if ( !v8 )
    {
      ((void (__fastcall *)(std::__shared_weak_count *))v6->__on_zero_shared)(v6);
      std::__shared_weak_count::__release_weak(v6);
    }
  }
  matrix::identityMatrix((__int64 *)&v12, &this->m_root.m_matrix, v5);
  sub_100171190(a3);
  *(_OWORD *)a3 = v12;
  v9 = v13;
  v10 = v14;
  v13 = 0;
  v12 = 0u;
  *(_QWORD *)(a3 + 16) = v9;
  *(_QWORD *)(a3 + 24) = v10;
  v15 = &v12;
  return sub_100171244(&v15);
}
