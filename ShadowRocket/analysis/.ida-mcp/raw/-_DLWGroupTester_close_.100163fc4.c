// -[DLWGroupTester close] @ 0x100163fc4
void __cdecl -[DLWGroupTester close](DLWGroupTester *self, SEL a2)
{
  id v3; // x20

  if ( (-[DLWGroupTester flags](self, "flags") & 1) == 0 )
  {
    os_unfair_lock_lock(&self->_lock);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester _prepareCleanup](self, "_prepareCleanup"));
    os_unfair_lock_unlock(&self->_lock);
    -[DLWGroupTester _disconnectStreams:](self, "_disconnectStreams:", v3);
    objc_release(v3);
  }
}
