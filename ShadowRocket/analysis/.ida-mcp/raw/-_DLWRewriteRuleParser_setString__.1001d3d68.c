// -[DLWRewriteRuleParser setString:] @ 0x1001d3d68
void __cdecl -[DLWRewriteRuleParser setString:](DLWRewriteRuleParser *self, SEL a2, id a3)
{
  __CFString *v4; // x0
  NSString *string; // x8

  if ( a3 )
    v4 = (__CFString *)objc_msgSend(a3, "copy");
  else
    v4 = &stru_100735290;
  string = self->_string;
  self->_string = &v4->isa;
  objc_release(string);
  self->_currentIndex = 0;
  self->_isEscaped = 0;
}
