// Result of IOplusNfc.initialize().
//
// Wire type is int32 (Java `int initialize()`, donor NDK
// `BpOplusNfc::initialize(OplusNfcStatus*)`).  The donor implementation
// writes 0 on every path and no client inspects the value, so only the
// observed member is declared here.  Declaring an unseen failure member
// would be fabricated ABI.
package vendor.oplus.hardware.nfc;

@VintfStability
@Backing(type="int")
enum OplusNfcStatus {
    OK = 0,
}
