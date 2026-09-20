// -[DLWRegexRule replaceMatchesWithString:macthed:] @ 0x100101be4
id __cdecl -[DLWRegexRule replaceMatchesWithString:macthed:](DLWRegexRule *self, SEL a2, id a3, bool *a4)
{
  id v5; // x0

  if ( self->re )
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[DLWRegexRule pcreExecuteWithString:macthed:](self, "pcreExecuteWithString:macthed:", a3, a4)));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule nsExecuteWithString:macthed:](self, "nsExecuteWithString:macthed:", a3, a4));
  return objc_autoreleaseReturnValue(v5);
}
