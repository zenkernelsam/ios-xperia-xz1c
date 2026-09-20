// _SecureTransportErrorMessage @ 0x100216d40
const char *__fastcall SecureTransportErrorMessage(int a1)
{
  const char *result; // x0

  if ( a1 <= -60034 )
  {
    if ( a1 > -67902 )
    {
      switch ( a1 )
      {
        case -67901:
          result = "The validity period in the certificate exceeds the maximum allowed.";
          break;
        case -67900:
          result = "The requested name is not allowed for this certificate.";
          break;
        case -67899:
          result = "The requested policy is not allowed for this certificate.";
          break;
        case -67898:
          result = "A timestamp authority revocation notification was issued.";
          break;
        case -67897:
          result = "A timestamp authority revocation warning was issued.";
          break;
        case -67896:
          result = "A timestamp transaction is waiting.";
          break;
        case -67895:
          result = "A timestamp transaction was rejected.";
          break;
        case -67894:
          result = "A signing time was expected but was not found.";
          break;
        case -67893:
          result = "The timestamp request cannot be handled due to system failure.";
          break;
        case -67892:
          result = "The additional information requested is not available.";
          break;
        case -67891:
          result = "The requested extension is not supported by the Timestamp Authority.";
          break;
        case -67890:
          result = "The requested policy is not supported by the Timestamp Authority.";
          break;
        case -67889:
          result = "The time source for the Timestamp Authority is not available.";
          break;
        case -67888:
          result = "The timestamp data submitted has the wrong format.";
          break;
        case -67887:
          result = "The timestamp transaction is not permitted or supported.";
          break;
        case -67886:
          result = "An unrecognized or unsupported Algorithm Identifier in timestamp.";
          break;
        case -67885:
          result = "The timestamp service is not available.";
          break;
        case -67884:
          result = "The timestamp was not trusted.";
          break;
        case -67883:
          result = "The timestamp was not valid.";
          break;
        case -67882:
          result = "A timestamp was expected but was not found.";
          break;
        case -67881:
          result = "The extended key usage extension was not marked critical.";
          break;
        case -67880:
          result = "A required certificate extension is missing.";
          break;
        case -67879:
          result = "The modify mode is not valid.";
          break;
        case -67878:
          result = "The new owner is not valid.";
          break;
        case -67877:
          result = "The index information is not valid.";
          break;
        case -67876:
          result = "The access request is not valid.";
          break;
        case -67875:
          result = "The database location is not valid.";
          break;
        case -67874:
          result = "The operator is not supported.";
          break;
        case -67873:
          result = "The number of selection predicates is not supported.";
          break;
        case -67872:
          result = "The query limits are not supported.";
          break;
        case -67871:
          result = "A missing value was detected.";
          break;
        case -67870:
          result = "The data store is open.";
          break;
        case -67869:
          result = "The database is locked.";
          break;
        case -67868:
          result = "The parsing module was not valid.";
          break;
        case -67867:
          result = "The field format was incompatible.";
          break;
        case -67866:
          result = "Too many fields were specified.";
          break;
        case -67865:
          result = "The number of record types is not supported.";
          break;
        case -67864:
          result = "The number of indexes is not supported.";
          break;
        case -67863:
          result = "The number of attributes is not supported.";
          break;
        case -67862:
          result = "The locality is not supported.";
          break;
        case -67861:
          result = "The index information is not supported.";
          break;
        case -67860:
          result = "The field format is not supported.";
          break;
        case -67859:
          result = "No field values were detected.";
          break;
        case -67858:
          result = "The CRL index was not valid.";
          break;
        case -67857:
          result = "The bundle information was not valid.";
          break;
        case -67856:
          result = "The request descriptor was not valid.";
          break;
        case -67855:
          result = "The requestor was not valid.";
          break;
        case -67854:
          result = "The validity period was not valid.";
          break;
        case -67853:
          result = "The encoding was not valid.";
          break;
        case -67852:
          result = "The tuple credentials are not valid.";
          break;
        case -67851:
          result = "The base ACLs are not valid.";
          break;
        case -67850:
          result = "The tuple group was not valid.";
          break;
        case -67849:
          result = "The service is not supported.";
          break;
        case -67848:
          result = "The address type is not supported.";
          break;
        case -67847:
          result = "The request was rejected.";
          break;
        case -67846:
          result = "The request was lost.";
          break;
        case -67845:
          result = "The trust policy had a rejected form.";
          break;
        case -67844:
          result = "No default authority was detected.";
          break;
        case -67843:
          result = "The certificate was not trusted.";
          break;
        case -67842:
          result = "Multiple values are not supported.";
          break;
        case -67841:
          result = "The tuple was not valid.";
          break;
        case -67840:
          result = "The stop-on policy was not valid.";
          break;
        case -67839:
          result = "The response vector was not valid.";
          break;
        case -67838:
          result = "The request inputs are not valid.";
          break;
        case -67837:
          result = "The trust policy reason was not valid.";
          break;
        case -67836:
          result = "The time specified was not valid.";
          break;
        case -67835:
          result = "The policy identifiers are not valid.";
          break;
        case -67834:
          result = "The index was not valid.";
          break;
        case -67833:
          result = "The identifier was not valid.";
          break;
        case -67832:
          result = "The ID was not valid.";
          break;
        case -67831:
          result = "The form type was not valid.";
          break;
        case -67830:
          result = "The CRL was not valid.";
          break;
        case -67829:
          result = "The CRL type was not valid.";
          break;
        case -67828:
          result = "The CRL encoding was not valid.";
          break;
        case -67827:
          result = "The CRL authority was not valid.";
          break;
        case -67826:
          result = "The certificate authority was not valid.";
          break;
        case -67825:
          result = "A verify action has failed.";
          break;
        case -67824:
          result = "The authority was not valid.";
          break;
        case -67823:
          result = "The action was not valid.";
          break;
        case -67822:
          result = "Insufficient credentials were detected.";
          break;
        case -67821:
          result = "The certificate was suspended.";
          break;
        case -67820:
          result = "The certificate was revoked.";
          break;
        case -67819:
          result = "The certificate is not yet valid.";
          break;
        case -67818:
          result = "An expired certificate was detected.";
          break;
        case -67817:
          result = "The certificate cannot operate.";
          break;
        case -67816:
          result = "An invalid CRL group was detected.";
          break;
        case -67815:
          result = "An invalid digest algorithm was detected.";
          break;
        case -67814:
          result = "The user is already logged in.";
          break;
        case -67813:
          result = "An invalid login name was detected.";
          break;
        case -67812:
          result = "A device verification failure has occurred.";
          break;
        case -67811:
          result = "The public key was inconsistent.";
          break;
        case -67810:
          result = "A block size mismatch occurred.";
          break;
        case -67809:
          result = "The query size is unknown.";
          break;
        case -67808:
          result = "A cryptographic verification failure has occurred.";
          break;
        case -67807:
          result = "A staged operation was not started.";
          break;
        case -67806:
          result = "A staged operation is in progress.";
          break;
        case -67805:
          result = "A wrapped key format attribute was missing.";
          break;
        case -67804:
          result = "A wrapped key format attribute was not valid.";
          break;
        case -67803:
          result = "A symmetric key format attribute was missing.";
          break;
        case -67802:
          result = "A symmetric key format attribute was not valid.";
          break;
        case -67801:
          result = "A private key format attribute was missing.";
          break;
        case -67800:
          result = "A private key format attribute was not valid.";
          break;
        case -67799:
          result = "A public key format attribute was missing.";
          break;
        case -67798:
          result = "A public key format attribute was not valid.";
          break;
        case -67797:
          result = "An access credentials attribute was missing.";
          break;
        case -67796:
          result = "An access credentials attribute was not valid.";
          break;
        case -67795:
          result = "A database handle attribute was missing.";
          break;
        case -67794:
          result = "A database handle attribute was not valid.";
          break;
        case -67793:
          result = "An iteration count attribute was missing.";
          break;
        case -67792:
          result = "An iteration count attribute was not valid.";
          break;
        case -67791:
          result = "A subprime attribute was missing.";
          break;
        case -67790:
          result = "A subprime attribute was not valid.";
          break;
        case -67789:
          result = "A base attribute was missing.";
          break;
        case -67788:
          result = "A base attribute was not valid.";
          break;
        case -67787:
          result = "A prime attribute was missing.";
          break;
        case -67786:
          result = "A prime attribute was not valid.";
          break;
        case -67785:
          result = "A version attribute was missing.";
          break;
        case -67784:
          result = "A version attribute was not valid.";
          break;
        case -67783:
          result = "An end date attribute was missing.";
          break;
        case -67782:
          result = "An end date attribute was not valid.";
          break;
        case -67781:
          result = "A start date attribute was missing.";
          break;
        case -67780:
          result = "A start date attribute was not valid.";
          break;
        case -67779:
          result = "An effective bits attribute was missing.";
          break;
        case -67778:
          result = "An effective bits attribute was not valid.";
          break;
        case -67777:
          result = "A mode attribute was missing.";
          break;
        case -67776:
          result = "A mode attribute was not valid.";
          break;
        case -67775:
          result = "A key type attribute was missing.";
          break;
        case -67774:
          result = "A key type attribute was not valid.";
          break;
        case -67773:
          result = "A label attribute was missing.";
          break;
        case -67772:
          result = "A label attribute was not valid.";
          break;
        case -67771:
          result = "An algorithm parameters attribute was missing.";
          break;
        case -67770:
          result = "An algorithm parameters attribute was not valid.";
          break;
        case -67769:
          result = "The number of rounds attribute was missing.";
          break;
        case -67768:
          result = "The number of rounds attribute was not valid.";
          break;
        case -67767:
          result = "An output size attribute was missing.";
          break;
        case -67766:
          result = "An output size attribute was not valid.";
          break;
        case -67765:
          result = "A block size attribute was missing.";
          break;
        case -67764:
          result = "A block size attribute was not valid.";
          break;
        case -67763:
          result = "A key length attribute was missing.";
          break;
        case -67762:
          result = "A key length attribute was not valid.";
          break;
        case -67761:
          result = "A passphrase attribute was missing.";
          break;
        case -67760:
          result = "A passphrase attribute was not valid.";
          break;
        case -67759:
          result = "A seed attribute was missing.";
          break;
        case -67758:
          result = "A seed attribute was not valid.";
          break;
        case -67757:
          result = "A random number attribute was missing.";
          break;
        case -67756:
          result = "A random number attribute was not valid.";
          break;
        case -67755:
          result = "A padding attribute was missing.";
          break;
        case -67754:
          result = "A padding attribute was not valid.";
          break;
        case -67753:
          result = "A salt attribute was missing.";
          break;
        case -67752:
          result = "A salt attribute was not valid.";
          break;
        case -67751:
          result = "An init vector attribute was missing.";
          break;
        case -67750:
          result = "An init vector attribute was not valid.";
          break;
        case -67749:
          result = "A key attribute was missing.";
          break;
        case -67748:
          result = "A key attribute was not valid.";
          break;
        case -67747:
          result = "An invalid algorithm was encountered.";
          break;
        case -67746:
          result = "An invalid context was encountered.";
          break;
        case -67745:
          result = "The output vector is not valid.";
          break;
        case -67744:
          result = "The input vector is not valid.";
          break;
        case -67743:
          result = "The vector of buffers is not supported.";
          break;
        case -67742:
          result = "The key format is not valid.";
          break;
        case -67741:
          result = "The key label is not supported.";
          break;
        case -67740:
          result = "The key label is not valid.";
          break;
        case -67739:
          result = "The key attribute mask is not supported.";
          break;
        case -67738:
          result = "The key attribute mask is not valid.";
          break;
        case -67737:
          result = "The key usage mask is not supported.";
          break;
        case -67736:
          result = "The key usage mask is not valid.";
          break;
        case -67735:
          result = "The key size is not supported.";
          break;
        case -67734:
          result = "The key header format is not supported.";
          break;
        case -67733:
          result = "The key header is inconsistent.";
          break;
        case -67732:
          result = "The key blob type is incorrect.";
          break;
        case -67731:
          result = "The key usage is incorrect.";
          break;
        case -67730:
          result = "An algorithm mismatch was encountered.";
          break;
        case -67729:
          result = "You are not logged in.";
          break;
        case -67728:
          result = "The CSP handle was busy.";
          break;
        case -67727:
          result = "A device error was encountered.";
          break;
        case -67726:
          result = "The privilege is not supported.";
          break;
        case -67725:
          result = "An output length error was encountered.";
          break;
        case -67724:
          result = "An input length error was encountered.";
          break;
        case -67723:
          result = "An event notification callback was not found.";
          break;
        case -67722:
          result = "A module was not found.";
          break;
        case -67721:
          result = "A module failed to initialize.";
          break;
        case -67720:
          result = "An attribute was not in the context.";
          break;
        case -67719:
          result = "An invalid subservice ID was encountered.";
          break;
        case -67718:
          result = "A module was not loaded.";
          break;
        case -67717:
          result = "An invalid service mask was encountered.";
          break;
        case -67716:
          result = "An invalid add-in function table was encountered.";
          break;
        case -67715:
          result = "A library reference was not found.";
          break;
        case -67714:
          result = "The add-in unload operation has failed.";
          break;
        case -67713:
          result = "An invalid key hierarchy was encountered.";
          break;
        case -67712:
          result = "An invalid key was encountered.";
          break;
        case -67711:
          result = "The add-in load operation has failed.";
          break;
        case -67710:
          result = "The EMM unload has failed.";
          break;
        case -67709:
          result = "The EMM load has failed.";
          break;
        case -67708:
          result = "An invalid PVC was encountered.";
          break;
        case -67707:
          result = "The PVC is already configured.";
          break;
        case -67706:
          result = "An invalid scope was encountered.";
          break;
        case -67705:
          result = "The privilege was not granted.";
          break;
        case -67704:
          result = "An incompatible version was encountered.";
          break;
        case -67703:
          result = "An invalid sample value was encountered.";
          break;
        case -67702:
          result = "An invalid ACL was encountered.";
          break;
        case -67701:
          result = "An invalid record was encountered.";
          break;
        case -67700:
          result = "Invalid access credentials were encountered.";
          break;
        case -67699:
          result = "An ACL change operation has failed.";
          break;
        case -67698:
          result = "An ACL add operation has failed.";
          break;
        case -67697:
          result = "An ACL replace operation has failed.";
          break;
        case -67696:
          result = "An ACL delete operation has failed.";
          break;
        case -67695:
          result = "A callback has failed.";
          break;
        case -67694:
          result = "An invalid value was detected.";
          break;
        case -67693:
          result = "The specified query was not valid.";
          break;
        case -67692:
          result = "The specified tag was not found.";
          break;
        case -67691:
          result = "An invalid certificate group was encountered.";
          break;
        case -67690:
          result = "An invalid certificate reference was encountered.";
          break;
        case -67689:
          result = "An invalid name was encountered.";
          break;
        case -67688:
          result = "An invalid signature was encountered.";
          break;
        case -67687:
          result = "An unknown tag was encountered.";
          break;
        case -67686:
          result = "A verification failure occurred.";
          break;
        case -67685:
          result = "An invalid number of fields were encountered.";
          break;
        case -67684:
          result = "The certificate revocation list is already signed.";
          break;
        case -67683:
          result = "An invalid network address was encountered.";
          break;
        case -67682:
          result = "An invalid passthrough ID was encountered.";
          break;
        case -67681:
          result = "An invalid DB list was encountered.";
          break;
        case -67680:
          result = "An invalid handle was encountered.";
          break;
        case -67679:
          result = "An invalid GUID was encountered.";
          break;
        case -67678:
          result = "A module manifest verification failure has occurred.";
          break;
        case -67677:
          result = "A function has failed.";
          break;
        case -67676:
          result = "Self-check has failed.";
          break;
        case -67675:
          result = "An invalid pointer was encountered.";
          break;
        case -67674:
          result = "A Module Directory Service error has occurred.";
          break;
        case -67673:
          result = "Invalid data was encountered.";
          break;
        case -67672:
          result = "A memory error has occurred.";
          break;
        case -67671:
          result = "An internal error has occurred.";
          break;
        case -67670:
          result = "A function address was not within the verified module.";
          break;
        case -67669:
          result = "A reference to the calling module was not found in the list of authorized callers.";
          break;
        case -67668:
          result = "The CSSM handle does not match with the service type.";
          break;
        case -67667:
          result = "A function was called without initializing CSSM.";
          break;
        case -67656:
          result = "An unknown qualified certificate statement was encountered.";
          break;
        case -67655:
          result = "An invalid certificate subject name was encountered.";
          break;
        case -67654:
          result = "The trust setting for this policy was set to Deny.";
          break;
        case -67653:
          result = "Resource signing has encountered an error in the extended key usage.";
          break;
        case -67652:
          result = "Resource signing has encountered an incorrect certificate chain length.";
          break;
        case -67651:
          result = "Code signing indicated use of a development-only certificate.";
          break;
        case -67650:
          result = "Code signing found no extended key usage.";
          break;
        case -67649:
          result = "Code signing encountered an incorrect path length constraint.";
          break;
        case -67648:
          result = "Code signing found no basic constraints.";
          break;
        case -67647:
          result = "Code signing encountered an incorrect certificate chain length.";
          break;
        case -67646:
          result = "The OCSP response nonce did not match the request.";
          break;
        case -67645:
          result = "The OCSP responder rejected this request as unauthorized.";
          break;
        case -67644:
          result = "The OCSP responder requires a signature.";
          break;
        case -67643:
          result = "The OCSP responder is busy, try again later.";
          break;
        case -67642:
          result = "The OCSP responder encountered an internal error.";
          break;
        case -67641:
          result = "The OCSP responder was given a malformed request.";
          break;
        case -67640:
          result = "The OCSP response had no signer.";
          break;
        case -67639:
          result = "The OCSP response had an invalid signature.";
          break;
        case -67638:
          result = "The record was modified.";
          break;
        case -67637:
          result = "The OCSP response was not trusted to a root or anchor certificate.";
          break;
        case -67636:
          result = "A network failure occurred.";
          break;
        case -67635:
          result = "An incomplete certificate revocation check occurred.";
          break;
        case -67634:
          result = "An end-of-data was detected.";
          break;
        case -67633:
          result = "The OCSP server did not recognize this certificate.";
          break;
        case -67632:
          result = "OCSP service is unavailable.";
          break;
        case -67631:
          result = "The OCSP request was incorrect or could not be parsed.";
          break;
        case -67630:
          result = "The OCSP response was incorrect or could not be parsed.";
          break;
        case -67629:
          result = "The appropriate extended key usage for SSL was not found.";
          break;
        case -67628:
          result = "The subject alternative name extension is not marked as critical.";
          break;
        case -67627:
          result = "No email address was found in the certificate.";
          break;
        case -67626:
          result = "The key usage extension is not marked as critical.";
          break;
        case -67625:
          result = "The key usage is not compatible with SMIME.";
          break;
        case -67624:
          result = "The appropriate extended key usage for SMIME was not found.";
          break;
        case -67623:
          result = "An email address mismatch was encountered.";
          break;
        case -67622:
          result = "The issuing distribution point was not valid.";
          break;
        case -67621:
          result = "The CRL policy failed.";
          break;
        case -67620:
          result = "The CRL is not trusted.";
          break;
        case -67619:
          result = "An unknown CRL extension was encountered.";
          break;
        case -67618:
          result = "An unknown certificate extension was encountered.";
          break;
        case -67617:
          result = "The CRL has a bad Uniform Resource Identifier.";
          break;
        case -67616:
          result = "The CRL server is down.";
          break;
        case -67615:
          result = "The CRL was not found.";
          break;
        case -67614:
          result = "The CRL is not yet valid.";
          break;
        case -67613:
          result = "The CRL has expired.";
          break;
        case -67612:
          result = "The root or anchor certificate is not valid.";
          break;
        case -67611:
          result = "The path length constraint was exceeded.";
          break;
        case -67610:
          result = "The ID linkage is not valid.";
          break;
        case -67609:
          result = "The extended key usage is not valid.";
          break;
        case -67608:
          result = "The key usage is not valid for the specified policy.";
          break;
        case -67607:
          result = "The subject key ID is not valid.";
          break;
        case -67606:
          result = "The authority key ID is not valid.";
          break;
        case -67605:
          result = "No basic CA constraints were found.";
          break;
        case -67604:
          result = "No basic constraints were found.";
          break;
        case -67603:
          result = "There is an unknown critical extension flag.";
          break;
        case -67602:
          result = "A host name mismatch has occurred.";
          break;
        case -67601:
          result = "The specified database has an incompatible key blob.";
          break;
        case -67600:
          result = "The specified database has an incompatible blob.";
          break;
        case -67599:
          result = "The specified database has an invalid key blob.";
          break;
        case -67598:
          result = "The specified database has an invalid blob.";
          break;
        case -67597:
          result = "The file is too big.";
          break;
        case -67596:
          result = "The quota was exceeded.";
          break;
        case -67595:
          result = "A SSLv2 rollback error has occurred.";
          break;
        case -67594:
          result = "A conversion error has occurred.";
          break;
        case -67593:
          result = "The specified key has an invalid end date.";
          break;
        case -67592:
          result = "The specified key has an invalid start date.";
          break;
        case -67591:
          result = "A signature mismatch has occurred.";
          break;
        case -67590:
          result = "The public key is incomplete.";
          break;
        case -67589:
          result = "Adding an application ACL subject failed.";
          break;
        case -67588:
          result = "A device failure has occurred.";
          break;
        case -67587:
          result = "A device reset has occurred.";
          break;
        case -67586:
          result = "The client ID is not correct.";
          break;
        case -67585:
          result = "The required service is not available.";
          break;
        case -67072:
          result = "unimplemented code signing feature";
          break;
        case -67071:
          result = "invalid API object reference";
          break;
        case -67070:
          result = "invalid or inappropriate API flag(s) specified";
          break;
        case -67069:
          result = "a required pointer argument was NULL";
          break;
        case -67068:
          result = "cannot find code object on disk";
          break;
        case -67067:
          result = "cannot locate guests using this attribute set";
          break;
        case -67066:
          result = "given attribute values are invalid";
          break;
        case -67065:
          result = "host has no guest with the requested attributes";
          break;
        case -67064:
          result = "ambiguous guest specification (host has multiple guests with these attribute values)";
          break;
        case -67063:
          result = "code identity has been invalidated";
          break;
        case -67062:
          result = "code object is not signed at all";
          break;
        case -67061:
          result = "invalid signature (code or signature have been modified)";
          break;
        case -67060:
          result = "the code cannot be read by the verifier (file system permissions etc.)";
          break;
        case -67059:
          result = "unsupported type or version of signature";
          break;
        case -67058:
          result = "a required plist file or resource is malformed";
          break;
        case -67057:
          result = "resources are present but not sealed by signature";
          break;
        case -67056:
          result = "code has no resources but signature indicates they must be present";
          break;
        case -67055:
          result = "the sealed resource directory is invalid";
          break;
        case -67054:
          result = "a sealed resource is missing or invalid";
          break;
        case -67053:
          result = "invalid resource specification rule(s)";
          break;
        case -67052:
          result = "invalid or corrupted code requirement(s)";
          break;
        case -67051:
          result = "unsupported type or version of code requirement(s)";
          break;
        case -67050:
          result = "code failed to satisfy specified code requirement(s)";
          break;
        case -67049:
          result = "object file format unrecognized, invalid, or unsuitable";
          break;
        case -67048:
          result = "internal error in Code Signing subsystem";
          break;
        case -67047:
          result = "code rejected its host";
          break;
        case -67046:
          result = "attempt to specify guest of code that is not a host";
          break;
        case -67045:
          result = "invalid or unsupported format for signature";
          break;
        case -67044:
          result = "host protocol violation - absolute guest path required";
          break;
        case -67043:
          result = "host protocol violation - contradictory hosting modes";
          break;
        case -67042:
          result = "host protocol violation - operation not allowed with/for a dedicated guest";
          break;
        case -67041:
          result = "host protocol violation - proxy hosting not engaged";
          break;
        case -67040:
          result = "host protocol violation - invalid guest state change request";
          break;
        case -67039:
          result = "host protocol violation - the given guest is not a guest of the given host";
          break;
        case -67037:
          result = "operation inapplicable or not supported for this type of code";
          break;
        case -67036:
          result = "signature too large to embed (size limitation of on-disk representation)";
          break;
        case -67035:
          result = "host protocol violation - invalid guest hash";
          break;
        case -67034:
          result = "the code on disk does not match what is running";
          break;
        case -67033:
          result = "permission to use a database denied";
          break;
        case -67032:
          result = "cannot access a database";
          break;
        case -67031:
          result = "host returned invalid or inconsistent guest attributes";
          break;
        case -67030:
          result = "invalid Info.plist (plist or signature have been modified)";
          break;
        case -67029:
          result = "the code has no main executable file";
          break;
        case -67028:
          result = "bundle format unrecognized, invalid, or unsuitable";
          break;
        case -67027:
          result = "no matches for search or update operation";
          break;
        case -67026:
          result = "File created by an AppSandbox, exec/open not allowed";
          break;
        case -67025:
          result = "presented data is out of date";
          break;
        case -67024:
          result = "a system database or file is corrupt";
          break;
        case -67023:
          result = "invalid resource directory (directory or signature have been modified)";
          break;
        case -67022:
          result = "nested code is unsigned";
          break;
        case -67021:
          result = "nested code is modified or invalid";
          break;
        case -67020:
          result = "monitor callback returned invalid value";
          break;
        case -67019:
          result = "the codesign_allocate helper tool cannot be found or used";
          break;
        case -67017:
          result = "library validation flag cannot be used with an i386 binary";
          break;
        case -67016:
          result = "unsupported resource found (something not a directory, file or symlink)";
          break;
        case -67015:
          result = "the main executable or Info.plist must be a regular file (no symlinks, etc.)";
          break;
        case -67014:
          result = "unsealed contents present in the bundle root";
          break;
        case -67013:
          result = "resource envelope is obsolete (custom omit rules)";
          break;
        case -67012:
          result = ".DS_Store files cannot be a symlink";
          break;
        case -67011:
          result = "bundle format is ambiguous (could be app or framework)";
          break;
        case -67010:
          result = "main executable failed strict validation";
          break;
        case -67009:
          result = "embedded framework contains modified or invalid version";
          break;
        case -67008:
          result = "unsealed contents present in the root directory of an embedded framework";
          break;
        case -67007:
          result = "resource envelope is obsolete (version 1 signature)";
          break;
        case -67006:
          result = "operation was terminated by explicit cancelation";
          break;
        case -67005:
          result = "invalid platform identifier or platform mismatch";
          break;
        case -67004:
          result = "code is too big for current signing format";
          break;
        case -67003:
          result = "invalid destination for symbolic link in bundle";
          break;
        case -67002:
          result = "the code is valid but does not seem to be an app";
          break;
        case -67001:
          result = "disk image format unrecognized, invalid, or unsuitable";
          break;
        case -67000:
          result = "a requested signature digest algorithm is not supported";
          break;
        case -66999:
          result = "resource fork, Finder information, or similar detritus not allowed";
          break;
        case -66998:
          result = "a Team Identifier string is invalid";
          break;
        case -66997:
          result = "a Team Identifier is wrong or inappropriate";
          break;
        case -66996:
          result = "signature is valid but signer is not trusted";
          break;
        case -66995:
          result = "the image contains multiple executable segments";
          break;
        case -66994:
          result = "invalid entitlement plist";
          break;
        case -66993:
          result = "an invalid runtime version was explicitly set";
          break;
        case -66992:
          result = "notarization indicates this code has been revoked";
          break;
        default:
          return "Unknown error.";
      }
      return result;
    }
    if ( a1 > -2147412987 )
    {
      switch ( a1 )
      {
        case -2147408896:
          return "Host name mismatch";
        case -2147408895:
          return "Non-understood extension with Critical flag true";
        case -2147408894:
          return "Basic Constraints extension required per policy, but not present";
        case -2147408893:
          return "Invalid BasicConstraints.CA";
        case -2147408892:
          return "Invalid Authority Key ID";
        case -2147408891:
          return "Invalid Subject Key ID";
        case -2147408890:
          return "Invalid Key Usage for policy";
        case -2147408889:
          return "Invalid Extended Key Usage for policy";
        case -2147408888:
          return "Invalid Subject/Authority Key ID Linkage";
        case -2147408887:
          return "PathLengthConstraint exceeded";
        case -2147408886:
          return "Cert group terminated at a root cert which did not self-verify";
        case -2147408885:
          return "CRL expired";
        case -2147408884:
          return "CRL not valid yet";
        case -2147408883:
          return "Cannot find appropriate CRL";
        case -2147408882:
          return "specified CRL server down";
        case -2147408881:
          return "illegible CRL distribution point URL";
        case -2147408880:
          return "Unknown critical cert extension";
        case -2147408879:
          return "Unknown critical CRL extension";
        case -2147408878:
          return "CRL not verifiable to anchor or root";
        case -2147408877:
          return "CRL verified to untrusted root";
        case -2147408876:
          return "CRL failed policy verification";
        case -2147408875:
          return "IssuingDistributionPoint extension violation";
        case -2147408874:
          return "Cert not found at specified issuerAltName";
        case -2147408873:
          return "Bad cert obtained from specified issuerAltName";
        case -2147408872:
          return "S/MIME Email address mismatch";
        case -2147408871:
          return "Appropriate S/MIME ExtendedKeyUsage not found";
        case -2147408870:
          return "S/MIME KeyUsage incompatibility";
        case -2147408869:
          return "S/MIME, cert with KeyUsage flagged !critical";
        case -2147408868:
          return "S/MIME, leaf with empty subject name and no email addrs in SubjectAltName";
        case -2147408867:
          return "S/MIME, leaf with empty subject name, SubjectAltName not critical";
        case -2147408866:
          return "Appropriate SSL ExtendedKeyUsage not found";
        case -2147408865:
          return "unparseable OCSP response";
        case -2147408864:
          return "unparseable OCSP request";
        case -2147408863:
          return "OCSP service unavailable";
        case -2147408862:
          return "OCSP status: cert unrecognized";
        case -2147408861:
          return "revocation check not successful for each cert";
        case -2147408860:
          return "general network error";
        case -2147408859:
          return "OCSP response not verifiable to anchor or root";
        case -2147408858:
          return "OCSP response verified to untrusted root";
        case -2147408857:
          return "OCSP response signature error";
        case -2147408856:
          return "No signer for OCSP response found";
        case -2147408855:
          return "OCSP responder status: malformed request";
        case -2147408854:
          return "OCSP responder status: internal error";
        case -2147408853:
          return "OCSP responder status: try later";
        case -2147408852:
          return "OCSP responder status: signature required";
        case -2147408851:
          return "OCSP responder status: unauthorized";
        case -2147408850:
          return "OCSP response nonce did not match request";
        case -2147408849:
          return "Illegal cert chain length for Code Signing";
        case -2147408848:
          return "Missing Basic Constraints for Code Signing";
        case -2147408847:
          return "Bad PathLengthConstraint for Code Signing";
        case -2147408846:
          return "Missing ExtendedKeyUsage for Code Signing";
        case -2147408845:
          return "Development style Code Signing Cert Detected";
        case -2147408844:
          return "Illegal cert chain length for Resource Signing";
        case -2147408843:
          return "Bad extended key usage for Resource Signing";
        case -2147408842:
          return "Trust Setting: deny";
        case -2147408841:
          return "Invalid empty SubjectName";
        case -2147408840:
          return "Unknown critical Qualified Cert Statement ID";
        case -2147408839:
          return "Missing required extension";
        case -2147408838:
          return "Extended key usage not marked critical";
        case -2147408837:
          return "Required name or identifier not present";
        case -2147408836:
          return "Certificate authority pinning mismatch";
        case -2147408835:
        case -2147408834:
        case -2147408833:
        case -2147408832:
        case -2147408831:
        case -2147408830:
        case -2147408829:
        case -2147408828:
        case -2147408827:
        case -2147408826:
        case -2147408825:
        case -2147408824:
        case -2147408823:
        case -2147408822:
        case -2147408821:
        case -2147408820:
        case -2147408819:
        case -2147408818:
        case -2147408817:
        case -2147408816:
        case -2147408815:
        case -2147408814:
        case -2147408813:
        case -2147408812:
        case -2147408811:
        case -2147408810:
        case -2147408809:
        case -2147408808:
        case -2147408807:
        case -2147408806:
        case -2147408805:
        case -2147408804:
        case -2147408803:
        case -2147408802:
        case -2147408801:
        case -2147408800:
        case -2147408799:
        case -2147408798:
        case -2147408797:
          return "Unknown error.";
        case -2147408796:
          return "cert request queued";
        case -2147408795:
          return "cert request redirected";
        case -2147408794:
          return "general server-reported error";
        case -2147408793:
          return "server-reported parameter error";
        case -2147408792:
          return "server-reported authorization error";
        case -2147408791:
          return "server-reported unimplemented";
        case -2147408790:
          return "server-reported not available";
        case -2147408789:
          return "server-reported already exists";
        case -2147408788:
          return "server-reported service error";
        case -2147408787:
          return "request already pending for specified user";
        case -2147408786:
          return "no request pending for specified user";
        case -2147408785:
          return "CSR failed to verify";
        case -2147408784:
          return "server reported failed consistency check";
        default:
          if ( a1 == -2147412986 )
          {
            result = "the internal data format version for a database's internal information (\" blob \") is invalid";
          }
          else
          {
            if ( a1 != -2147412985 )
              return "Unknown error.";
            result = "the internal data format version for a database's internal information (\" blob \") is invalid";
          }
          break;
      }
      return result;
    }
    if ( a1 > -2147412993 )
    {
      if ( a1 > -2147412990 )
      {
        if ( a1 == -2147412989 )
          return "an operation failed because a file was too large";
        else
          return "a keychain database's internal information (\" blob \") is invalid";
      }
      else if ( a1 == -2147412992 )
      {
        return "The OpenParameters argument passed to CSSM_DL_DbCreate or CSSM_DL_DbOpen was neither NULL nor a pointer t"
               "o a valid CSSM_APPLEDL_OPEN_PARAMETERS structure.";
      }
      else if ( a1 == -2147412991 )
      {
        return "an operation failed because the disk was full";
      }
      else
      {
        return "an operation failed because a disk quota was exceeded";
      }
    }
    if ( a1 > -2147415037 )
    {
      switch ( a1 )
      {
        case -2147415036:
          return "Key end date invalid";
        case -2147415035:
          return "Keychain Syncing error codes";
        case -2147415034:
          return "SSLv2 padding check: rollback attack detected";
      }
    }
    else
    {
      switch ( a1 )
      {
        case -2147415039:
          return "An attempt was made to use a public key which is incomplete due to the lack of algorithm-specific parameters.";
        case -2147415038:
          return "a code signature match failed";
        case -2147415037:
          return "Key start date invalid";
      }
    }
    return "Unknown error.";
  }
  if ( a1 <= -9887 )
  {
    if ( a1 <= -26268 )
    {
      switch ( a1 )
      {
        case -60033:
          return "The requested socket address is invalid (must be 0-1023 inclusive).";
        case -60032:
          return "An invalid status was returned during execution of a privileged tool.";
        case -60031:
          return "The specified program could not be executed.";
        case -60030:
        case -60029:
        case -60028:
        case -60027:
        case -60026:
        case -60025:
        case -60024:
        case -60023:
        case -60022:
        case -60021:
        case -60020:
        case -60019:
        case -60018:
        case -60017:
        case -60016:
        case -60015:
        case -60014:
        case -60013:
        case -60012:
          return "Unknown error.";
        case -60011:
          return "The provided option flag(s) are invalid for this authorization operation.";
        case -60010:
          return "The authorization is not allowed to be created from an external format.";
        case -60009:
          return "The authorization is not allowed to be converted to an external format.";
        case -60008:
          return "Unable to obtain authorization for this operation.";
        case -60007:
          return "The authorization was denied since no user interaction was possible.";
        case -60006:
          return "The authorization was canceled by the user.";
        case -60005:
          return "The authorization was denied.";
        case -60004:
          return "The returned authorization is invalid.";
        case -60003:
          return "The authorization tag is invalid.";
        case -60002:
          return "The authorization reference is invalid.";
        case -60001:
          return "The authorization rights are invalid.";
        default:
          if ( a1 == -34018 )
          {
            result = "A required entitlement isn't present.";
          }
          else
          {
            if ( a1 != -26275 )
              return "Unknown error.";
            result = "Unable to decode the provided data.";
          }
          break;
      }
    }
    else
    {
      switch ( a1 )
      {
        case -25320:
          result = "In dark wake, no UI possible";
          break;
        case -25319:
          result = "The specified preferences domain is not valid.";
          break;
        case -25318:
          result = "One or more certificates required to validate this certificate cannot be found.";
          break;
        case -25317:
          result = "The contents of this item cannot be modified.";
          break;
        case -25316:
          result = "The contents of this item cannot be retrieved.";
          break;
        case -25315:
          result = "User interaction is required, but is currently not allowed.";
          break;
        case -25314:
          result = "A required component (policy module) could not be loaded. You may need to restart your computer.";
          break;
        case -25313:
          result = "A required component (certificate module) could not be loaded. You may need to restart your computer.";
          break;
        case -25312:
          result = "A required component (data storage module) could not be loaded. You may need to restart your computer.";
          break;
        case -25311:
          result = "This item specifies a key size which is too large or too small.";
          break;
        case -25310:
          result = "This keychain was created by a different version of the system software and cannot be opened.";
          break;
        case -25309:
          result = "The specified attribute could not be modified.";
          break;
        case -25308:
          result = "User interaction is not allowed.";
          break;
        case -25307:
          result = "A default keychain could not be found.";
          break;
        case -25306:
          result = "The specified item does not appear to be a valid keychain item.";
          break;
        case -25305:
          result = "Unable to search the current keychain.";
          break;
        case -25304:
          result = "The specified item is no longer valid. It may have been deleted from the keychain.";
          break;
        case -25303:
          result = "The specified attribute does not exist.";
          break;
        case -25302:
          result = "This item contains information which is too large or in a format that cannot be displayed.";
          break;
        case -25301:
          result = "There is not enough memory available to use the specified item.";
          break;
        case -25300:
          result = "The specified item could not be found in the keychain.";
          break;
        case -25299:
          result = "The specified item already exists in the keychain.";
          break;
        case -25298:
          result = "The specified callback function is not valid.";
          break;
        case -25297:
          result = "The specified callback function is already installed.";
          break;
        case -25296:
          result = "A keychain with the same name already exists.";
          break;
        case -25295:
          result = "The specified keychain is not a valid keychain file.";
          break;
        case -25294:
          result = "The specified keychain could not be found.";
          break;
        case -25293:
          result = "The user name or passphrase you entered is not correct.";
          break;
        case -25292:
          result = "This keychain cannot be modified.";
          break;
        case -25291:
          result = "No keychain is available. You may need to restart your computer.";
          break;
        case -25290:
        case -25289:
        case -25288:
        case -25287:
        case -25286:
        case -25285:
        case -25284:
        case -25283:
        case -25282:
        case -25281:
        case -25280:
        case -25279:
        case -25278:
        case -25277:
        case -25276:
        case -25275:
        case -25274:
        case -25273:
        case -25272:
        case -25271:
        case -25270:
        case -25269:
        case -25268:
        case -25267:
        case -25266:
        case -25265:
        case -25255:
        case -25254:
        case -25253:
        case -25252:
        case -25251:
        case -25250:
        case -25249:
        case -25248:
        case -25247:
        case -25246:
          return "Unknown error.";
        case -25264:
          result = "MAC verification failed during PKCS12 import (wrong password?)";
          break;
        case -25263:
          result = "No Trust Settings were found.";
          break;
        case -25262:
          result = "The Trust Settings Record was corrupted.";
          break;
        case -25261:
          result = "The password reference was invalid.";
          break;
        case -25260:
          result = "Passphrase is required for import/export.";
          break;
        case -25259:
          result = "An attempt was made to import multiple private keys.";
          break;
        case -25258:
          result = "Key material must be wrapped for export.";
          break;
        case -25257:
          result = "Unknown format in import.";
          break;
        case -25256:
          result = "Import/Export format unsupported.";
          break;
        case -25245:
          result = "No trust results are available.";
          break;
        case -25244:
          result = "Invalid attempt to change the owner of this item.";
          break;
        case -25243:
          result = "The specified item has no access control.";
          break;
        case -25242:
          result = "The specified trust setting is invalid.";
          break;
        case -25241:
          result = "The specified policy cannot be found.";
          break;
        case -25240:
          result = "The specified access control list is not in standard (simple) form.";
          break;
        default:
          if ( a1 != -26267 )
            return "Unknown error.";
          result = "A certificate was not signed by its proposed parent.";
          break;
      }
    }
  }
  else
  {
    if ( a1 > -5047 )
    {
      if ( a1 > -129 )
      {
        if ( a1 <= -50 )
        {
          if ( a1 > -62 )
          {
            if ( a1 == -61 )
              return "Write permissions error.";
            if ( a1 == -50 )
              return "One or more parameters passed to a function were not valid.";
          }
          else
          {
            if ( a1 == -128 )
              return "User canceled the operation.";
            if ( a1 == -108 )
              return "Failed to allocate memory.";
          }
        }
        else if ( a1 <= -35 )
        {
          if ( a1 == -49 )
            return "File already open with write permission.";
          if ( a1 == -36 )
            return "I/O error.";
        }
        else
        {
          switch ( a1 )
          {
            case -34:
              return "The disk is full.";
            case -4:
              return "Function or operation not implemented.";
            case 0:
              return "No error.";
          }
        }
      }
      else if ( a1 <= -910 )
      {
        if ( a1 > -5001 )
        {
          if ( a1 == -5000 )
            return "Access to this item was denied.";
          if ( a1 == -1854 )
            return "The location (URL) of this item is missing or improperly formatted.";
        }
        else
        {
          if ( a1 == -5046 )
            return "This AppleShare IP server is configured to not allow users to save passwords for automatic login. Con"
                   "tact the server administrator for more information.";
          if ( a1 == -5023 )
            return "Authentication failed. The password for this server may have changed since the item was added to the keychain.";
        }
      }
      else if ( a1 <= -674 )
      {
        if ( a1 == -909 )
          return "Bad parameter or invalid state for operation.";
        if ( a1 == -674 )
          return "A helper application to open the specified URL could not be found.";
      }
      else
      {
        switch ( a1 )
        {
          case -673:
            return "The specified location (URL) is an unknown type, or does not contain enough information.";
          case -193:
            return "A required resource is missing or damaged.";
          case -192:
            return "A required resource could not be found.";
        }
      }
      return "Unknown error.";
    }
    switch ( a1 )
    {
      case -9886:
        result = "ATS violation: peer certificate is not issued by trusted peer";
        break;
      case -9885:
        result = "ATS violation: peer certificate hash algorithm is not ATS compliant";
        break;
      case -9884:
        result = "ATS violation: peer leaf certificate hash algorithm is not ATS compliant";
        break;
      case -9883:
        result = "ATS violation: peer key size is not ATS compliant";
        break;
      case -9882:
        result = "ATS violation: selected ciphersuite is not ATS compliant";
        break;
      case -9881:
        result = "ATS violation: minimum protocol version is not ATS compliant";
        break;
      case -9880:
        result = "ATS violation";
        break;
      case -9865:
        result = "unknown or unrecognized name";
        break;
      case -9864:
        result = "unknown PSK identity";
        break;
      case -9863:
        result = "certificate required";
        break;
      case -9862:
        result = "bad OCSP response";
        break;
      case -9861:
        result = "missing extension";
        break;
      case -9860:
        result = "inappropriate fallback";
        break;
      case -9859:
        result = "decode failed";
        break;
      case -9858:
        result = "handshake failed";
        break;
      case -9857:
        result = "decompression failed";
        break;
      case -9856:
        result = "peer rejected unexpected message";
        break;
      case -9855:
        result = "unsupported TLS extension";
        break;
      case -9854:
        result = "TLS configuration failed";
        break;
      case -9853:
        result = "network timeout triggered";
        break;
      case -9852:
        result = "transport (socket) shutdown, e.g., TCP RST or FIN.";
        break;
      case -9851:
        result = "SNI";
        break;
      case -9850:
        result = "weak ephemeral dh key";
        break;
      case -9849:
        result = "unexpected (skipped) record in DTLS";
        break;
      case -9848:
        result = "configuration error";
        break;
      case -9847:
      case -9822:
        result = "record overflow";
        break;
      case -9846:
      case -9820:
        result = "bad MAC";
        break;
      case -9845:
        result = "decryption failure";
        break;
      case -9844:
        result = "peer dropped connection before responding";
        break;
      case -9843:
        result = "peer host name mismatch";
        break;
      case -9842:
        result = "server has requested a client cert";
        break;
      case -9841:
        result = "peer cert is valid, or was ignored if verification disabled";
        break;
      case -9840:
        result = "no renegotiation allowed";
        break;
      case -9839:
        result = "user canceled";
        break;
      case -9838:
        result = "internal error";
        break;
      case -9837:
        result = "insufficient security";
        break;
      case -9836:
        result = "bad protocol version";
        break;
      case -9835:
        result = "export restriction";
        break;
      case -9834:
        result = "decryption error";
        break;
      case -9833:
        result = "decoding error";
        break;
      case -9832:
        result = "access denied";
        break;
      case -9831:
        result = "unknown Cert Authority";
        break;
      case -9830:
        result = "illegal parameter";
        break;
      case -9829:
        result = "unknown certificate";
        break;
      case -9828:
        result = "certificate expired";
        break;
      case -9827:
        result = "certificate revoked";
        break;
      case -9826:
        result = "bad unsupported cert format";
        break;
      case -9825:
        result = "misc. bad certificate";
        break;
      case -9824:
        result = "handshake failure";
        break;
      case -9823:
        result = "decompression failure";
        break;
      case -9821:
        result = "decryption failed";
        break;
      case -9819:
        result = "unexpected message received";
        break;
      case -9818:
        result = "bad SSLCipherSuite";
        break;
      case -9817:
        result = "insufficient buffer provided";
        break;
      case -9816:
        result = "server closed session with no notification";
        break;
      case -9815:
        result = "chain had a cert not yet valid";
        break;
      case -9814:
        result = "chain had an expired cert";
        break;
      case -9813:
        result = "cert chain not verified by root";
        break;
      case -9812:
        result = "valid cert chain, untrusted root";
        break;
      case -9811:
        result = "module attach failure";
        break;
      case -9810:
        result = "Internal error";
        break;
      case -9809:
        result = "underlying cryptographic error";
        break;
      case -9808:
        result = "bad certificate format";
        break;
      case -9807:
        result = "invalid certificate chain";
        break;
      case -9806:
        result = "connection closed via error";
        break;
      case -9805:
        result = "connection closed gracefully";
        break;
      case -9804:
        result = "attempt to restore an unknown session";
        break;
      case -9803:
        result = "I/O would block (not fatal)";
        break;
      case -9802:
        result = "Fatal alert";
        break;
      case -9801:
        result = "Cipher Suite negotiation failure";
        break;
      case -9800:
        result = "SSL protocol error";
        break;
      default:
        return "Unknown error.";
    }
  }
  return result;
}
