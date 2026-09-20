// -[DLWRuleManager resetCidrs] @ 0x100087e74
void __cdecl -[DLWRuleManager resetCidrs](DLWRuleManager *self, SEL a2)
{
  -[DLWRuleManager setMinCidrValue:](self, "setMinCidrValue:", 0xFFFFFFFFLL);
  -[DLWRuleManager setMaxCidrValue:](self, "setMaxCidrValue:", 0);
  if ( self->ipv4set.first )
    sub_10014DF64(&self->ipv4set);
  if ( self->ipv6set.first )
    sub_10014DF64(&self->ipv6set);
  sub_10014DE98(&self->ipv4set);
  sub_10014DE98(&self->ipv6set);
}
