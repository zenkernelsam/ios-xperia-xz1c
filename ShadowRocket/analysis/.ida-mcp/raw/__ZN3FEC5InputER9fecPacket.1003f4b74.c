// __ZN3FEC5InputER9fecPacket @ 0x1003f4b74
uint64_t __usercall FEC::Input@<X0>(__int64 *__return_ptr a1@<X8>, FEC *this@<X0>, fecPacket *a3@<X1>)
{
  uint64_t result; // x0
  unsigned __int64 v7; // x22
  fecPacket *end; // x23
  fecPacket *begin; // x24
  fecPacket *v10; // x26
  fecPacket *v11; // x25
  int v12; // t1
  fecPacket *v13; // x8
  fecPacket *v14; // x8
  fecPacket *v15; // x25
  fecPacket *v16; // x8
  unsigned int v17; // w10
  int v18; // w9
  int v19; // w28
  unsigned int v20; // w11
  unsigned int v21; // w20
  unsigned int totalShards; // w1
  unsigned int v23; // w23
  unsigned int v24; // w27
  unsigned int v25; // w22
  int v26; // w9
  unsigned int v27; // w10
  fecPacket *v28; // x20
  fecPacket *v29; // x21
  unsigned __int64 v30; // x8
  unsigned __int64 v31; // x24
  bool v32; // vf
  int v33; // w9
  unsigned int v34; // w20
  __int64 v35; // x1
  unsigned __int64 v36; // x22
  int v37; // w26
  int v38; // w25
  int v39; // w21
  unsigned int v40; // w27
  int v41; // w8
  unsigned __int64 v42; // x28
  fecPacket *v43; // x8
  unsigned int *v44; // x9
  unsigned int v45; // w20
  char *v47; // x9
  unsigned __int64 v49; // x9
  int dataShards; // w8
  __int64 v52; // x8
  __int64 v53; // x9
  __int64 v54; // x20
  unsigned __int64 v55; // x24
  _QWORD *v56; // x0
  unsigned __int64 v57; // x11
  int v58; // w8
  __int64 v59; // x20
  unsigned __int64 i; // x22
  fecPacket *v61; // x22
  int v62; // t1
  fecPacket *v63; // x8
  __int64 *v64; // [xsp+0h] [xbp-90h]
  char v65; // [xsp+Fh] [xbp-81h] BYREF
  void *__p[3]; // [xsp+10h] [xbp-80h] BYREF
  __int64 v67; // [xsp+28h] [xbp-68h] BYREF
  __int64 v68; // [xsp+30h] [xbp-60h]

  *a1 = 0;
  a1[1] = 0;
  a1[2] = 0;
  if ( !dword_1007EE95C )
    mach_timebase_info((mach_timebase_info_t)&kcp_current_ms(void)::timebase);
  result = mach_absolute_time();
  v7 = result * (unsigned int)kcp_current_ms(void)::timebase / (unsigned int)dword_1007EE95C / 0xF4240;
  if ( (unsigned int)(v7 - this->lastCheck) >> 4 <= 0x752 )
  {
    end = this->rx.__end_;
  }
  else
  {
    begin = this->rx.__begin_;
    end = this->rx.__end_;
    if ( this->rx.__begin_ == end )
    {
      end = this->rx.__begin_;
    }
    else
    {
      do
      {
        if ( (unsigned int)(v7 - *((_DWORD *)begin + 6)) < 0x7531 )
        {
          begin = (fecPacket *)((char *)begin + 32);
        }
        else
        {
          if ( (fecPacket *)((char *)begin + 32) == end )
          {
            v14 = end;
            end = begin;
          }
          else
          {
            v10 = begin;
            v11 = begin;
            do
            {
              v12 = *((_DWORD *)v11 + 8);
              v11 = (fecPacket *)((char *)v11 + 32);
              *(_DWORD *)v10 = v12;
              *((_WORD *)v10 + 2) = *((_WORD *)v10 + 18);
              result = sub_100171328((char *)v10 + 8, (char *)v10 + 40);
              *((_DWORD *)v10 + 6) = *((_DWORD *)v10 + 14);
              v13 = (fecPacket *)((char *)v10 + 64);
              v10 = v11;
            }
            while ( v13 != end );
            v14 = this->rx.__end_;
            end = v11;
          }
          if ( v14 != end )
          {
            do
            {
              v15 = (fecPacket *)((char *)v14 - 32);
              result = sub_1001711EC((char *)v14 - 24);
              v14 = v15;
            }
            while ( v15 != end );
          }
          this->rx.__end_ = end;
        }
      }
      while ( begin != end );
    }
    this->lastCheck = v7;
  }
  v16 = this->rx.__begin_;
  v17 = *(_DWORD *)a3;
  v18 = ((unsigned __int64)(end - this->rx.__begin_) >> 5) - 1;
  while ( 1 )
  {
    v19 = v18;
    if ( v18 < 0 )
      break;
    v20 = *((_DWORD *)v16 + 8 * (v18 & 0x7FFFFFFF));
    if ( v17 == v20 )
      return result;
    --v18;
    if ( v17 > v20 )
    {
      v21 = v18 + 2;
      goto LABEL_26;
    }
  }
  v21 = 0;
LABEL_26:
  v64 = a1;
  result = sub_1003F5098(this, (char *)v16 + 32 * v21, a3);
  totalShards = this->totalShards;
  v23 = *(_DWORD *)a3 / totalShards * totalShards;
  v24 = totalShards - 1;
  v25 = v23 - *(_DWORD *)a3;
  v26 = (v21 + v25) & ~((int)(v21 + v25) >> 31);
  v27 = totalShards - 1 + v26;
  v28 = this->rx.__begin_;
  v29 = this->rx.__end_;
  v30 = (v29 - this->rx.__begin_) >> 5;
  if ( v30 <= (int)v27 )
    v31 = (unsigned int)(v30 - 1);
  else
    v31 = v27;
  v32 = __OFSUB__((_DWORD)v31, v26);
  v33 = v31 - v26;
  if ( !((v33 < 0) ^ v32 | (v33 == 0)) && v33 + 1 >= this->dataShards )
  {
    sub_1003F5D54(&v67);
    v34 = v25;
    v35 = this->totalShards;
    v65 = 0;
    sub_1003F5DD0(__p, v35, &v65);
    v36 = 0;
    v37 = 0;
    v38 = 0;
    v39 = 0;
    v40 = v24 + v23;
    if ( v19 < 0 )
      v41 = -1;
    else
      v41 = v19;
    v42 = (v34 + v41 + 1) & ~((int)(v34 + v41 + 1) >> 31);
    v43 = this->rx.__begin_;
    do
    {
      v44 = (unsigned int *)((char *)v43 + 32 * v42);
      v45 = *v44;
      if ( *v44 <= v40 && v45 >= v23 )
      {
        sub_1003F5220(v67 + 16LL * (v45 % this->totalShards), v44 + 2);
        *(_QWORD *)((char *)__p[0] + (((unsigned __int64)(v45 % this->totalShards) >> 3) & 0x1FFFFFF8)) |= 1LL << (v45 % this->totalShards);
        v43 = this->rx.__begin_;
        v47 = (char *)this->rx.__begin_ + 32 * v42;
        if ( *((_WORD *)v47 + 2) == 241 )
          ++v38;
        if ( v39++ == 0 )
          v37 = v42;
        v49 = *(_QWORD *)(*((_QWORD *)v47 + 1) + 8LL) - **((_QWORD **)v47 + 1);
        if ( v49 > v36 )
          v36 = v49;
      }
    }
    while ( v45 <= v40 && v42++ < v31 );
    dataShards = this->dataShards;
    if ( v38 != dataShards )
    {
      if ( v39 < dataShards )
      {
LABEL_67:
        if ( __p[0] )
          operator delete(__p[0]);
        __p[0] = &v67;
        result = sub_100171244(__p);
        v28 = this->rx.__begin_;
        v29 = this->rx.__end_;
        v30 = (v29 - this->rx.__begin_) >> 5;
        goto LABEL_70;
      }
      v53 = v67;
      v52 = v68;
      if ( v68 != v67 )
      {
        v54 = 0;
        v55 = 0;
        do
        {
          v56 = *(_QWORD **)(v53 + v54);
          if ( v56 )
          {
            v65 = 0;
            v57 = v56[1] - *v56;
            if ( v36 <= v57 )
            {
              if ( v36 < v57 )
                v56[1] = *v56 + v36;
            }
            else
            {
              sub_1003F6074((int)v56, v36 - v57);
              v53 = v67;
              v52 = v68;
            }
          }
          ++v55;
          v54 += 16;
        }
        while ( v55 < (v52 - v53) >> 4 );
      }
      ReedSolomon::Reconstruct(&this->enc, &v67);
      v58 = this->dataShards;
      if ( v58 >= 1 )
      {
        v59 = 0;
        for ( i = 0; (__int64)i < v58; ++i )
        {
          if ( ((*(_QWORD *)((char *)__p[0] + ((i >> 3) & 0x1FFFFFFFFFFFFFF8LL)) >> i) & 1) == 0 )
          {
            sub_1003F5374(v64, v67 + v59);
            v58 = this->dataShards;
          }
          v59 += 16;
        }
      }
    }
    sub_1003F5298(this, (char *)this->rx.__begin_ + 32 * v37, (char *)this->rx.__begin_ + 32 * v37 + 32 * (__int64)v39);
    goto LABEL_67;
  }
LABEL_70:
  if ( v30 > this->rxlimit )
  {
    if ( (fecPacket *)((char *)v28 + 32) != v29 )
    {
      v61 = v28;
      do
      {
        v62 = *((_DWORD *)v61 + 8);
        v61 = (fecPacket *)((char *)v61 + 32);
        *(_DWORD *)v28 = v62;
        *((_WORD *)v28 + 2) = *((_WORD *)v28 + 18);
        result = sub_100171328((char *)v28 + 8, (char *)v28 + 40);
        *((_DWORD *)v28 + 6) = *((_DWORD *)v28 + 14);
        v63 = (fecPacket *)((char *)v28 + 64);
        v28 = v61;
      }
      while ( v63 != v29 );
      v29 = this->rx.__end_;
      v28 = v61;
    }
    for ( ; v29 != v28; v29 = (fecPacket *)((char *)v29 - 32) )
      result = sub_1001711EC((char *)v29 - 24);
    this->rx.__end_ = v28;
  }
  return result;
}
