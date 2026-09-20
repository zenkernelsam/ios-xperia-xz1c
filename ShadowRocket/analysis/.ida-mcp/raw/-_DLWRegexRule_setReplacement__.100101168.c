// -[DLWRegexRule setReplacement:] @ 0x100101168
void __cdecl -[DLWRegexRule setReplacement:](DLWRegexRule *self, SEL a2, id a3)
{
  id v5; // x19
  NSString *replacement; // x0

  v5 = objc_retain(a3);
  objc_storeStrong((id *)&self->_replacement, a3);
  if ( -[DLWRegexRule isRewrite](self, "isRewrite") )
  {
    if ( !objc_msgSend(v5, "length") )
    {
      replacement = self->_replacement;
      self->_replacement = (NSString *)CFSTR("_");
      objc_release(replacement);
    }
  }
  else if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("-")) )
  {
    -[DLWRegexRule setIsUrlRegex:](self, "setIsUrlRegex:", 1);
  }
  objc_release(v5);
}
