// -[DLWRuleManager isBlockAllQUIC] @ 0x10008f9e0
bool __cdecl -[DLWRuleManager isBlockAllQUIC](DLWRuleManager *self, SEL a2)
{
  return self->_quicBlockingPolicy == 2;
}
