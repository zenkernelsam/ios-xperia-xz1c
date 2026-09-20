// __ZN3FEC3NewEiii @ 0x1003f4844
__int64 *__usercall FEC::New@<X0>(FEC *__return_ptr a1@<X8>, FEC *this@<X0>, ReedSolomon *a3@<X1>, int a4@<W2>)
{
  int v5; // w21
  int v6; // w22
  unsigned int v7; // w23
  __int64 *result; // x0
  void *exception; // x20
  ReedSolomon v11; // [xsp+8h] [xbp-C8h] BYREF
  void *p_parity; // [xsp+88h] [xbp-48h] BYREF

  if ( (int)a3 < 1 || a4 <= 0 || (v5 = (int)a3, v6 = (int)this, v7 = a4 + (_DWORD)a3, a4 + (int)a3 > (int)this) )
  {
    exception = __cxa_allocate_exception(0x10u);
    sub_1003F4998(exception, "invalid arguments");
    __cxa_throw(
      exception,
      (struct type_info *)&`typeinfo for'std::invalid_argument,
      (void (__fastcall *)(void *))&std::invalid_argument::~invalid_argument);
  }
  ReedSolomon::New((__int64 *)&v11.m_dataShards, a3, a4, a4);
  FEC::FEC(a1, &v11);
  p_parity = &v11.parity;
  sub_100171244(&p_parity);
  p_parity = &v11.tree.m_root.m_children;
  sub_100171244(&p_parity);
  p_parity = &v11.tree;
  sub_100171244(&p_parity);
  p_parity = &v11.m;
  result = (__int64 *)sub_100171244(&p_parity);
  a1->rxlimit = v6;
  a1->dataShards = v5;
  a1->parityShards = a4;
  a1->totalShards = v7;
  a1->paws = (0xFFFFFFFF / v7 - 1) * v7;
  return result;
}
