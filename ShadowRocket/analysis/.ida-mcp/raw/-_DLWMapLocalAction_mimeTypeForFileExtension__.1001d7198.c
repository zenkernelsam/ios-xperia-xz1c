// -[DLWMapLocalAction mimeTypeForFileExtension:] @ 0x1001d7198
id __cdecl -[DLWMapLocalAction mimeTypeForFileExtension:](DLWMapLocalAction *self, SEL a2, id a3)
{
  const __CFString *PreferredIdentifierForTag; // x0
  const __CFString *v4; // x19
  __CFString *v5; // x20

  PreferredIdentifierForTag = UTTypeCreatePreferredIdentifierForTag(kUTTagClassFilenameExtension, (CFStringRef)a3, 0);
  if ( PreferredIdentifierForTag )
  {
    v4 = PreferredIdentifierForTag;
    v5 = (__CFString *)UTTypeCopyPreferredTagWithClass(PreferredIdentifierForTag, kUTTagClassMIMEType);
    CFRelease(v4);
  }
  else
  {
    v5 = 0;
  }
  return objc_autoreleaseReturnValue(v5);
}
