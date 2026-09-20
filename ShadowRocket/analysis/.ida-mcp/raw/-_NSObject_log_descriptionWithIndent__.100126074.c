// -[NSObject log_descriptionWithIndent:] @ 0x100126074
id __cdecl -[NSObject log_descriptionWithIndent:](NSObject *self, SEL a2, unsigned __int64 a3)
{
  id v5; // x0

  if ( ((unsigned int)-[NSObject conformsToProtocol:](self, "conformsToProtocol:", &OBJC_PROTOCOL___NSFastEnumeration)
      & 1) != 0 )
    v5 = objc_retainAutoreleasedReturnValue(-[NSObject log_fastEnumerationDescriptionWithIndent:](self, "log_fastEnumerationDescriptionWithIndent:", a3));
  else
    v5 = objc_retainAutoreleasedReturnValue(-[NSObject description](self, "description"));
  return objc_autoreleaseReturnValue(v5);
}
