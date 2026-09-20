// -[DLWGroupTester reset] @ 0x100163f80
void __cdecl -[DLWGroupTester reset](DLWGroupTester *self, SEL a2)
{
  if ( (-[DLWGroupTester flags](self, "flags") & 1) == 0 )
  {
    os_unfair_lock_lock(&self->_lock);
    -[DLWGroupTester _reset](self, "_reset");
    os_unfair_lock_unlock(&self->_lock);
  }
}
