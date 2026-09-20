// -[DLWGroupTester testStreamDidDisconnect:] @ 0x100166ab4
void __cdecl -[DLWGroupTester testStreamDidDisconnect:](DLWGroupTester *self, SEL a2, id a3)
{
  id v4; // x20
  unsigned int v5; // w21

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v5 = -[DLWGroupTester _handleTestStreamDisconnect:](self, "_handleTestStreamDisconnect:", v4);
  objc_release(v4);
  os_unfair_lock_unlock(&self->_lock);
  if ( v5 )
    -[DLWGroupTester _doNextTesting](self, "_doNextTesting");
}
