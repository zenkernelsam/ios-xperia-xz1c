// __ZN11ReedSolomon6EncodeERNSt3__16vectorINS0_10shared_ptrINS1_IhNS0_9allocatorIhEEEEEENS3_IS6_EEEE @ 0x1003f94f0
__int64 __fastcall ReedSolomon::Encode(__int64 a1, _QWORD *a2)
{
  void *exception; // x20
  _QWORD v5[3]; // [xsp+8h] [xbp-58h] BYREF
  _QWORD v6[3]; // [xsp+20h] [xbp-40h] BYREF
  _QWORD *v7; // [xsp+38h] [xbp-28h] BYREF

  if ( *(_DWORD *)(a1 + 8) != (__int64)(a2[1] - *a2) >> 4 )
  {
    exception = __cxa_allocate_exception(0x10u);
    sub_1003F4998(exception, "too few shards given");
    __cxa_throw(
      exception,
      (struct type_info *)&`typeinfo for'std::invalid_argument,
      (void (__fastcall *)(void *))&std::invalid_argument::~invalid_argument);
  }
  ReedSolomon::checkShards();
  memset(v6, 0, sizeof(v6));
  sub_1003F570C(v6);
  memset(v5, 0, sizeof(v5));
  sub_1003F570C(v5);
  ReedSolomon::codeSomeShards(a1, a1 + 104, v5, v6, *(unsigned int *)(a1 + 4));
  v7 = v5;
  sub_100171244(&v7);
  v5[0] = v6;
  return sub_100171244(v5);
}
