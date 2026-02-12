# GENERATED ON 12:39PM on February 12, 2026
# BY Ts Mem Map Builder VERSION v0.47
# HASH: DA3CCF14A7B3D5CBECFDEC1A7734D8BA8BDE15E2B037851055FC0706BE57B024

from dataclasses import dataclass, field
from typing import Any, ClassVar, Type


class ReadOnlyError(Exception):
    pass


class RegisterReset:
    """Descriptor class for a register reset property"""

    def __get__(self, _, obj_type: Type["MemRegister"]) -> int:
        """
        Compute the reset value of the register as being
        the concatenation of its fields' reset values
        """
        return sum(
            attribute.reset << attribute.offset
            for attribute in obj_type.__dict__.values()
            if isinstance(attribute, MemField)
        )


class ReadOnlyMeta(type):
    """Metaclass to ensure attributes cannot be written"""

    def __setattr__(self, name: str, value: Any) -> None:
        raise ReadOnlyError(
            f"{self.__qualname__}: cannot set "
            f"{name} to {value=:#x}: attribute is read-only"
        )

    def __repr__(self) -> str:
        return self.__qualname__


@dataclass(frozen=True, repr=False)
class MemField:
    """Field class"""

    address: int
    offset: int
    width: int
    reset: int
    mask: int = field(init=False, repr=False)

    def __post_init__(self) -> None:
        object.__setattr__(self, "mask", (2**self.width - 1) << self.offset)

    def __repr__(self) -> str:
        return (
            f"{self.__class__.__name__}("
            f"address={self.address:#010x}, "
            f"offset={self.offset}, "
            f"width={self.width}, "
            f"reset={self.reset:#x})"
        )


class MemRegister(metaclass=ReadOnlyMeta):
    """Register class"""

    address: ClassVar[int]
    reset: ClassVar[int] = RegisterReset()  # type: ignore


class MemRegion(metaclass=ReadOnlyMeta):
    """Region class"""

    address: ClassVar[int]


class MemTop(metaclass=ReadOnlyMeta):
    """Top class"""


class TROPIC01_APPLICATION_CO(MemTop):
    class CO(MemRegion):
        address: ClassVar[int] = 0x0

        class CFG_GPO(MemRegister):
            address: ClassVar[int] = 0x14
            GPO_FUNC = MemField(0x14, 0, 3, 0x7)

        class CFG_SLEEP_MODE(MemRegister):
            address: ClassVar[int] = 0x18
            SLEEP_MODE_EN = MemField(0x18, 0, 1, 0x1)

        class CFG_UAP_PAIRING_KEY_WRITE(MemRegister):
            address: ClassVar[int] = 0x20
            WRITE_PKEY_SLOT_0 = MemField(0x20, 0, 8, 0xFF)
            WRITE_PKEY_SLOT_1 = MemField(0x20, 8, 8, 0xFF)
            WRITE_PKEY_SLOT_2 = MemField(0x20, 16, 8, 0xFF)
            WRITE_PKEY_SLOT_3 = MemField(0x20, 24, 8, 0xFF)

        class CFG_UAP_PAIRING_KEY_READ(MemRegister):
            address: ClassVar[int] = 0x24
            READ_PKEY_SLOT_0 = MemField(0x24, 0, 8, 0xFF)
            READ_PKEY_SLOT_1 = MemField(0x24, 8, 8, 0xFF)
            READ_PKEY_SLOT_2 = MemField(0x24, 16, 8, 0xFF)
            READ_PKEY_SLOT_3 = MemField(0x24, 24, 8, 0xFF)

        class CFG_UAP_PAIRING_KEY_INVALIDATE(MemRegister):
            address: ClassVar[int] = 0x28
            INVALIDATE_PKEY_SLOT_0 = MemField(0x28, 0, 8, 0xFF)
            INVALIDATE_PKEY_SLOT_1 = MemField(0x28, 8, 8, 0xFF)
            INVALIDATE_PKEY_SLOT_2 = MemField(0x28, 16, 8, 0xFF)
            INVALIDATE_PKEY_SLOT_3 = MemField(0x28, 24, 8, 0xFF)

        class CFG_UAP_R_CONFIG_WRITE_ERASE(MemRegister):
            address: ClassVar[int] = 0x30
            R_CONFIG_WRITE_ERASE = MemField(0x30, 0, 8, 0xFF)

        class CFG_UAP_R_CONFIG_READ(MemRegister):
            address: ClassVar[int] = 0x34
            R_CONFIG_READ_CFG = MemField(0x34, 0, 8, 0xFF)
            R_CONFIG_READ_FUNC = MemField(0x34, 8, 8, 0xFF)

        class CFG_UAP_I_CONFIG_WRITE(MemRegister):
            address: ClassVar[int] = 0x40
            I_CONFIG_WRITE_CFG = MemField(0x40, 0, 8, 0xFF)
            I_CONFIG_WRITE_FUNC = MemField(0x40, 8, 8, 0xFF)

        class CFG_UAP_I_CONFIG_READ(MemRegister):
            address: ClassVar[int] = 0x44
            I_CONFIG_READ_CFG = MemField(0x44, 0, 8, 0xFF)
            I_CONFIG_READ_FUNC = MemField(0x44, 8, 8, 0xFF)

        class CFG_UAP_PING(MemRegister):
            address: ClassVar[int] = 0x100
            PING = MemField(0x100, 0, 8, 0xFF)

        class CFG_UAP_R_MEM_DATA_WRITE(MemRegister):
            address: ClassVar[int] = 0x110
            WRITE_UDATA_SLOT_0_127 = MemField(0x110, 0, 8, 0xFF)
            WRITE_UDATA_SLOT_128_255 = MemField(0x110, 8, 8, 0xFF)
            WRITE_UDATA_SLOT_256_383 = MemField(0x110, 16, 8, 0xFF)
            WRITE_UDATA_SLOT_384_511 = MemField(0x110, 24, 8, 0xFF)

        class CFG_UAP_R_MEM_DATA_READ(MemRegister):
            address: ClassVar[int] = 0x114
            READ_UDATA_SLOT_0_127 = MemField(0x114, 0, 8, 0xFF)
            READ_UDATA_SLOT_128_255 = MemField(0x114, 8, 8, 0xFF)
            READ_UDATA_SLOT_256_383 = MemField(0x114, 16, 8, 0xFF)
            READ_UDATA_SLOT_384_511 = MemField(0x114, 24, 8, 0xFF)

        class CFG_UAP_R_MEM_DATA_ERASE(MemRegister):
            address: ClassVar[int] = 0x118
            ERASE_UDATA_SLOT_0_127 = MemField(0x118, 0, 8, 0xFF)
            ERASE_UDATA_SLOT_128_255 = MemField(0x118, 8, 8, 0xFF)
            ERASE_UDATA_SLOT_256_383 = MemField(0x118, 16, 8, 0xFF)
            ERASE_UDATA_SLOT_384_511 = MemField(0x118, 24, 8, 0xFF)

        class CFG_UAP_RANDOM_VALUE_GET(MemRegister):
            address: ClassVar[int] = 0x120
            RANDOM_VALUE_GET = MemField(0x120, 0, 8, 0xFF)

        class CFG_UAP_ECC_KEY_GENERATE(MemRegister):
            address: ClassVar[int] = 0x130
            GEN_ECCKEY_SLOT_0_7 = MemField(0x130, 0, 8, 0xFF)
            GEN_ECCKEY_SLOT_8_15 = MemField(0x130, 8, 8, 0xFF)
            GEN_ECCKEY_SLOT_16_23 = MemField(0x130, 16, 8, 0xFF)
            GEN_ECCKEY_SLOT_24_31 = MemField(0x130, 24, 8, 0xFF)

        class CFG_UAP_ECC_KEY_STORE(MemRegister):
            address: ClassVar[int] = 0x134
            STORE_ECCKEY_SLOT_0_7 = MemField(0x134, 0, 8, 0xFF)
            STORE_ECCKEY_SLOT_8_15 = MemField(0x134, 8, 8, 0xFF)
            STORE_ECCKEY_SLOT_16_23 = MemField(0x134, 16, 8, 0xFF)
            STORE_ECCKEY_SLOT_24_31 = MemField(0x134, 24, 8, 0xFF)

        class CFG_UAP_ECC_KEY_READ(MemRegister):
            address: ClassVar[int] = 0x138
            READ_ECCKEY_SLOT_0_7 = MemField(0x138, 0, 8, 0xFF)
            READ_ECCKEY_SLOT_8_15 = MemField(0x138, 8, 8, 0xFF)
            READ_ECCKEY_SLOT_16_23 = MemField(0x138, 16, 8, 0xFF)
            READ_ECCKEY_SLOT_24_31 = MemField(0x138, 24, 8, 0xFF)

        class CFG_UAP_ECC_KEY_ERASE(MemRegister):
            address: ClassVar[int] = 0x13C
            ERASE_ECCKEY_SLOT_0_7 = MemField(0x13C, 0, 8, 0xFF)
            ERASE_ECCKEY_SLOT_8_15 = MemField(0x13C, 8, 8, 0xFF)
            ERASE_ECCKEY_SLOT_16_23 = MemField(0x13C, 16, 8, 0xFF)
            ERASE_ECCKEY_SLOT_24_31 = MemField(0x13C, 24, 8, 0xFF)

        class CFG_UAP_ECDSA_SIGN(MemRegister):
            address: ClassVar[int] = 0x140
            ECDSA_ECCKEY_SLOT_0_7 = MemField(0x140, 0, 8, 0xFF)
            ECDSA_ECCKEY_SLOT_8_15 = MemField(0x140, 8, 8, 0xFF)
            ECDSA_ECCKEY_SLOT_16_23 = MemField(0x140, 16, 8, 0xFF)
            ECDSA_ECCKEY_SLOT_24_31 = MemField(0x140, 24, 8, 0xFF)

        class CFG_UAP_EDDSA_SIGN(MemRegister):
            address: ClassVar[int] = 0x144
            EDDSA_ECCKEY_SLOT_0_7 = MemField(0x144, 0, 8, 0xFF)
            EDDSA_ECCKEY_SLOT_8_15 = MemField(0x144, 8, 8, 0xFF)
            EDDSA_ECCKEY_SLOT_16_23 = MemField(0x144, 16, 8, 0xFF)
            EDDSA_ECCKEY_SLOT_24_31 = MemField(0x144, 24, 8, 0xFF)

        class CFG_UAP_MCOUNTER_INIT(MemRegister):
            address: ClassVar[int] = 0x150
            MCOUNTER_INIT_0_3 = MemField(0x150, 0, 8, 0xFF)
            MCOUNTER_INIT_4_7 = MemField(0x150, 8, 8, 0xFF)
            MCOUNTER_INIT_8_11 = MemField(0x150, 16, 8, 0xFF)
            MCOUNTER_INIT_12_15 = MemField(0x150, 24, 8, 0xFF)

        class CFG_UAP_MCOUNTER_GET(MemRegister):
            address: ClassVar[int] = 0x154
            MCOUNTER_GET_0_3 = MemField(0x154, 0, 8, 0xFF)
            MCOUNTER_GET_4_7 = MemField(0x154, 8, 8, 0xFF)
            MCOUNTER_GET_8_11 = MemField(0x154, 16, 8, 0xFF)
            MCOUNTER_GET_12_15 = MemField(0x154, 24, 8, 0xFF)

        class CFG_UAP_MCOUNTER_UPDATE(MemRegister):
            address: ClassVar[int] = 0x158
            MCOUNTER_UPDATE_0_3 = MemField(0x158, 0, 8, 0xFF)
            MCOUNTER_UPDATE_4_7 = MemField(0x158, 8, 8, 0xFF)
            MCOUNTER_UPDATE_8_11 = MemField(0x158, 16, 8, 0xFF)
            MCOUNTER_UPDATE_12_15 = MemField(0x158, 24, 8, 0xFF)

        class CFG_UAP_MAC_AND_DESTROY(MemRegister):
            address: ClassVar[int] = 0x160
            MACANDD_0_31 = MemField(0x160, 0, 8, 0xFF)
            MACANDD_32_63 = MemField(0x160, 8, 8, 0xFF)
            MACANDD_64_95 = MemField(0x160, 16, 8, 0xFF)
            MACANDD_96_127 = MemField(0x160, 24, 8, 0xFF)
