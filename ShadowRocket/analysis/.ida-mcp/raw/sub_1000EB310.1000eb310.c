// sub_1000EB310 @ 0x1000eb310
__int64 __fastcall sub_1000EB310(os_unfair_lock_s *a1)
{
  int v1; // w8

  v1 = a1[27]._os_unfair_lock_opaque - 1;
  a1[27]._os_unfair_lock_opaque = v1;
  if ( v1 )
  {
    os_unfair_lock_unlock(a1 + 24);
    return 0;
  }
  else
  {
    sub_1000EB220();
    return 1;
  }
}
