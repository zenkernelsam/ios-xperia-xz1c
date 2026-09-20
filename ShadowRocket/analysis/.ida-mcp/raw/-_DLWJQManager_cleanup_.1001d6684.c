// -[DLWJQManager cleanup] @ 0x1001d6684
void __cdecl -[DLWJQManager cleanup](DLWJQManager *self, SEL a2)
{
  jq_state **p_jq; // x19

  p_jq = &self->_jq;
  if ( self->_jq )
  {
    jq_teardown(&self->_jq, a2);
    *p_jq = 0;
  }
}
