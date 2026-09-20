// __ZN3FEC6DecodeEPhm @ 0x1003f4a24
void __usercall FEC::Decode(__int64 *__return_ptr a1@<X8>, FEC *this@<X0>, unsigned __int8 *a3@<X1>)
{
  __int64 *v5; // x19
  char *v6; // x22
  std::__shared_weak_count *v7; // x19
  unsigned __int64 *p_shared_owners; // x8
  unsigned __int64 v9; // x9
  unsigned __int8 *v10; // [xsp+8h] [xbp-58h] BYREF
  __int64 v11; // [xsp+10h] [xbp-50h] BYREF
  std::__shared_weak_count *v12; // [xsp+18h] [xbp-48h]
  timeval v13; // [xsp+20h] [xbp-40h] BYREF
  char *v14; // [xsp+30h] [xbp-30h] BYREF
  char v15; // [xsp+3Fh] [xbp-21h] BYREF

  a1[1] = 0;
  v5 = a1 + 1;
  a1[2] = 0;
  *(_DWORD *)a1 = this->rx.__begin_;
  *((_WORD *)a1 + 2) = WORD2(this->rx.__begin_);
  v6 = (char *)&this->rx.__begin_ + 6;
  v14 = (char *)&this->rx.__begin_ + 6;
  gettimeofday(&v13, 0);
  *((_DWORD *)a1 + 6) = v13.tv_usec / 1000 + 1000 * LODWORD(v13.tv_sec);
  v10 = &a3[(_QWORD)v6 - 6];
  sub_1003F57E0(&v11, &v15, &v14, &v10);
  sub_100171328(v5, &v11);
  v7 = v12;
  if ( v12 )
  {
    p_shared_owners = (unsigned __int64 *)&v12->__shared_owners_;
    do
      v9 = __ldaxr(p_shared_owners);
    while ( __stlxr(v9 - 1, p_shared_owners) );
    if ( !v9 )
    {
      ((void (__fastcall *)(std::__shared_weak_count *))v7->__on_zero_shared)(v7);
      std::__shared_weak_count::__release_weak(v7);
    }
  }
}
