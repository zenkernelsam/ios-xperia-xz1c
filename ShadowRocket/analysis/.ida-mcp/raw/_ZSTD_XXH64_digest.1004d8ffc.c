// _ZSTD_XXH64_digest @ 0x1004d8ffc
__int64 __fastcall ZSTD_XXH64_digest(_QWORD *a1)
{
  __int64 v1; // x9

  if ( *a1 < 0x20u )
    v1 = a1[3] + 0x27D4EB2F165667C5LL;
  else
    v1 = 0x9E3779B185EBCA87LL
       * ((0x9E3779B185EBCA87LL
         * ((0x9E3779B185EBCA87LL
           * ((0x9E3779B185EBCA87LL
             * ((__ROR8__(a1[2], 57) + __ROR8__(a1[1], 63) + __ROR8__(a1[3], 52) + __ROR8__(a1[4], 46))
              ^ (0x9E3779B185EBCA87LL * __ROR8__(0xC2B2AE3D27D4EB4FLL * a1[1], 33)))
             - 0x7A1435883D4D519DLL)
            ^ (0x9E3779B185EBCA87LL * __ROR8__(0xC2B2AE3D27D4EB4FLL * a1[2], 33)))
           - 0x7A1435883D4D519DLL)
          ^ (0x9E3779B185EBCA87LL * __ROR8__(0xC2B2AE3D27D4EB4FLL * a1[3], 33)))
         - 0x7A1435883D4D519DLL)
        ^ (0x9E3779B185EBCA87LL * __ROR8__(0xC2B2AE3D27D4EB4FLL * a1[4], 33)))
       - 0x7A1435883D4D519DLL;
  return sub_1004D90D8(v1 + *a1);
}
