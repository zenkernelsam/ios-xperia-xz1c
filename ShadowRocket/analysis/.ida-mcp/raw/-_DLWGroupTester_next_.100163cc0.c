// -[DLWGroupTester next] @ 0x100163cc0
void __cdecl -[DLWGroupTester next](DLWGroupTester *self, SEL a2)
{
  if ( (-[DLWGroupTester flags](self, "flags") & 1) == 0 )
  {
    os_unfair_lock_lock(&self->_lock);
    -[DLWGroupTester _next](self, "_next");
    os_unfair_lock_unlock(&self->_lock);
  }
}
