// __ZN3FEC6EncodeERNSt3__16vectorINS0_10shared_ptrINS1_IhNS0_9allocatorIhEEEEEENS3_IS6_EEEE @ 0x1003f5494
__int64 __fastcall FEC::Encode(__int64 a1, __int64 a2)
{
  __int64 v4; // x8
  _QWORD **v5; // x21
  unsigned __int64 v6; // x9
  _QWORD **v7; // x10
  _QWORD *v8; // t1
  unsigned __int64 v9; // x11
  _QWORD **v10; // x23
  _QWORD *v11; // x0
  unsigned __int64 v12; // x10
  std::__shared_weak_count *v13; // x22
  unsigned __int64 *p_shared_owners; // x8
  unsigned __int64 v15; // x9
  __int64 v17; // [xsp+0h] [xbp-50h] BYREF
  std::__shared_weak_count *v18; // [xsp+8h] [xbp-48h]
  unsigned __int64 v19; // [xsp+10h] [xbp-40h] BYREF
  char v20; // [xsp+1Fh] [xbp-31h] BYREF

  v4 = *(unsigned int *)(a1 + 28);
  v5 = *(_QWORD ***)a2;
  if ( (int)v4 < 1 )
  {
    v6 = 0;
  }
  else
  {
    v6 = 0;
    v7 = *(_QWORD ***)a2;
    do
    {
      v8 = *v7;
      v7 += 2;
      v9 = v8[1] - *v8;
      if ( v9 > v6 )
        v6 = v9;
      --v4;
    }
    while ( v4 );
  }
  v19 = v6;
  v10 = *(_QWORD ***)(a2 + 8);
  while ( v5 != v10 )
  {
    v11 = *v5;
    if ( *v5 )
    {
      LOBYTE(v17) = 0;
      v12 = v11[1] - *v11;
      if ( v19 <= v12 )
      {
        if ( v19 < v12 )
          v11[1] = *v11 + v19;
      }
      else
      {
        sub_1003F6074((int)v11, v19 - v12);
      }
    }
    else
    {
      sub_1003F6180(&v17, &v20, &v19);
      sub_100171328(v5, &v17);
      v13 = v18;
      if ( v18 )
      {
        p_shared_owners = (unsigned __int64 *)&v18->__shared_owners_;
        do
          v15 = __ldaxr(p_shared_owners);
        while ( __stlxr(v15 - 1, p_shared_owners) );
        if ( !v15 )
        {
          ((void (__fastcall *)(std::__shared_weak_count *))v13->__on_zero_shared)(v13);
          std::__shared_weak_count::__release_weak(v13);
        }
      }
    }
    v5 += 2;
  }
  return ReedSolomon::Encode(a1 + 48, a2);
}
