// -[DLWRuleResult pauseIfNeeded] @ 0x1001bf098
void __cdecl -[DLWRuleResult pauseIfNeeded](DLWRuleResult *self, SEL a2)
{
  if ( !-[DLWRuleResult isFinal](self, "isFinal") )
    -[DLWRuleResult setFlags:](self, "setFlags:", -[DLWRuleResult flags](self, "flags") | 8);
}
