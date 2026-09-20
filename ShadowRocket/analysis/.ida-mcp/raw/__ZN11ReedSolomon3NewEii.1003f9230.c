// __ZN11ReedSolomon3NewEii @ 0x1003f9230
__int64 *__usercall ReedSolomon::New@<X0>(__int64 *__return_ptr a1@<X8>, inversionTree *this@<X0>, int a3@<W1>)
{
  void *v6; // x8
  __int64 v7; // x8
  __int64 v8; // x9
  __int64 v9; // x8
  __int64 v10; // x9
  __int64 v11; // x22
  __int64 v12; // x20
  __int64 v13; // x21
  void *exception; // x19
  __int128 v16; // [xsp+0h] [xbp-C0h] BYREF
  __int64 v17; // [xsp+10h] [xbp-B0h]
  __int64 v18; // [xsp+18h] [xbp-A8h]
  __int128 v19; // [xsp+20h] [xbp-A0h] BYREF
  __int64 v20; // [xsp+30h] [xbp-90h]
  matrix v21; // [xsp+40h] [xbp-80h] BYREF
  matrix v22; // [xsp+68h] [xbp-58h] BYREF
  __int128 *v23; // [xsp+88h] [xbp-38h] BYREF

  if ( (int)this < 1 || a3 <= 0 )
  {
    exception = __cxa_allocate_exception(0x10u);
    sub_1003F4998(exception, "cannot create Encoder with zero or less data/parity shards");
    goto LABEL_9;
  }
  if ( (unsigned int)(a3 + (_DWORD)this) >= 0x100 )
  {
    exception = __cxa_allocate_exception(0x10u);
    sub_1003F4998(exception, "cannot create Encoder with 255 or more data+parity shards");
LABEL_9:
    __cxa_throw(
      exception,
      (struct type_info *)&`typeinfo for'std::invalid_argument,
      (void (__fastcall *)(void *))&std::invalid_argument::~invalid_argument);
  }
  ReedSolomon::ReedSolomon((ReedSolomon *)a1, this, a3);
  matrix::vandermonde((matrix *)*((unsigned int *)a1 + 2), *(_DWORD *)a1, &v22);
  matrix::SubMatrix(&v22, 0, 0, (int)this, (int)this, &v21);
  matrix::Invert(&v21, (__int64)&v16);
  sub_100171190(&v21);
  *(_OWORD *)&v21.data.__begin_ = v16;
  v6 = (void *)v17;
  v17 = 0;
  v16 = 0u;
  v21.data.var0.__cap_ = v6;
  *(_QWORD *)&v21.rows = v18;
  v23 = &v16;
  sub_100171244(&v23);
  matrix::Multiply(&v22, &v21, (__int64)&v16);
  sub_100171190(a1 + 2);
  *((_OWORD *)a1 + 1) = v16;
  v7 = v17;
  v8 = v18;
  v17 = 0;
  v16 = 0u;
  a1[4] = v7;
  a1[5] = v8;
  v23 = &v16;
  sub_100171244(&v23);
  inversionTree::newInversionTree(this, a3, (__int64)&v16);
  sub_100171190(a1 + 6);
  *((_OWORD *)a1 + 3) = v16;
  v9 = v17;
  v10 = v18;
  v17 = 0;
  v16 = 0u;
  a1[8] = v9;
  a1[9] = v10;
  sub_100171190(a1 + 10);
  *((_OWORD *)a1 + 5) = v19;
  a1[12] = v20;
  v20 = 0;
  v19 = 0u;
  v23 = &v19;
  sub_100171244(&v23);
  v23 = &v16;
  sub_100171244(&v23);
  sub_1003F5D54(&v16);
  sub_100171190(a1 + 13);
  *(_OWORD *)(a1 + 13) = v16;
  a1[15] = v17;
  v17 = 0;
  v16 = 0u;
  v23 = &v16;
  sub_100171244(&v23);
  v11 = 0;
  v12 = 16LL * (unsigned int)this;
  v13 = 16LL * (unsigned int)a3;
  do
  {
    sub_1003F5220(a1[13] + v11, a1[2] + v12);
    v12 += 16;
    v11 += 16;
  }
  while ( v13 != v11 );
  *(_QWORD *)&v16 = &v21;
  sub_100171244(&v16);
  *(_QWORD *)&v16 = &v22;
  return (__int64 *)sub_100171244(&v16);
}
