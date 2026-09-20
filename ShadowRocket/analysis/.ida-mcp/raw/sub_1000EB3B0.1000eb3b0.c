// sub_1000EB3B0 @ 0x1000eb3b0
void __fastcall sub_1000EB3B0(os_unfair_lock_s *a1)
{
  os_unfair_lock_lock(a1 + 24);
  ++a1[27]._os_unfair_lock_opaque;
}
