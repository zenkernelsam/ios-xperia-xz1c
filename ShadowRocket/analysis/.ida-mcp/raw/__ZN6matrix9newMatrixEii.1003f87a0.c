// __ZN6matrix9newMatrixEii @ 0x1003f87a0
void __usercall matrix::newMatrix(matrix *this@<X0>, int a2@<W1>, __int64 a3@<X8>)
{
  __int64 v4; // x20
  std::__shared_weak_count *v5; // x21
  unsigned __int64 *p_shared_owners; // x8
  unsigned __int64 v7; // x9
  __int64 i; // x22
  std::__shared_weak_count *v9; // x21
  unsigned __int64 *v10; // x8
  unsigned __int64 v11; // x9
  void *exception; // x19
  __int64 v13; // [xsp+8h] [xbp-38h] BYREF
  std::__shared_weak_count *v14; // [xsp+10h] [xbp-30h]
  int v15; // [xsp+18h] [xbp-28h] BYREF
  char v16; // [xsp+1Fh] [xbp-21h] BYREF

  v15 = a2;
  if ( (int)this < 1 || a2 <= 0 )
  {
    exception = __cxa_allocate_exception(0x10u);
    sub_1003F4998(exception, "invalid arguments");
    __cxa_throw(
      exception,
      (struct type_info *)&`typeinfo for'std::invalid_argument,
      (void (__fastcall *)(void *))&std::invalid_argument::~invalid_argument);
  }
  *(_QWORD *)a3 = 0;
  *(_QWORD *)(a3 + 8) = 0;
  *(_QWORD *)(a3 + 16) = 0;
  *(_DWORD *)(a3 + 24) = (_DWORD)this;
  *(_DWORD *)(a3 + 28) = a2;
  v4 = (unsigned int)this;
  v13 = 0;
  v14 = 0;
  sub_10016C660(a3, (unsigned int)this, &v13);
  v5 = v14;
  if ( v14 )
  {
    p_shared_owners = (unsigned __int64 *)&v14->__shared_owners_;
    do
      v7 = __ldaxr(p_shared_owners);
    while ( __stlxr(v7 - 1, p_shared_owners) );
    if ( !v7 )
    {
      ((void (__fastcall *)(std::__shared_weak_count *))v5->__on_zero_shared)(v5);
      std::__shared_weak_count::__release_weak(v5);
    }
  }
  for ( i = 0; i != v4; ++i )
  {
    sub_1003F908C(&v13, &v16, &v15);
    sub_100171328(*(_QWORD *)a3 + 16 * i, &v13);
    v9 = v14;
    if ( v14 )
    {
      v10 = (unsigned __int64 *)&v14->__shared_owners_;
      do
        v11 = __ldaxr(v10);
      while ( __stlxr(v11 - 1, v10) );
      if ( !v11 )
      {
        ((void (__fastcall *)(std::__shared_weak_count *))v9->__on_zero_shared)(v9);
        std::__shared_weak_count::__release_weak(v9);
      }
    }
  }
}
