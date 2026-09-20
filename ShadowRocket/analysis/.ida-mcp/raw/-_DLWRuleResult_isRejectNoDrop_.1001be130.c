// -[DLWRuleResult isRejectNoDrop] @ 0x1001be130
bool __cdecl -[DLWRuleResult isRejectNoDrop](DLWRuleResult *self, SEL a2)
{
  unsigned __int64 v3; // x0
  int v4; // w9
  _BOOL4 v5; // w0

  if ( (-[DLWRuleResult flags](self, "flags") & 0x20) != 0 )
  {
    LOBYTE(v5) = -[NSString isEqualToString:](self->_name, "isEqualToString:", CFSTR("REJECT-NO-DROP"));
  }
  else
  {
    v3 = -[DLWRuleResult value](self, "value");
    if ( (v3 & 0x10) != 0 )
      v4 = 63;
    else
      v4 = 15;
    return ((v4 & (unsigned int)(v3 >> 8)) == 7) & ((unsigned int)v3 >> 5);
  }
  return v5;
}
