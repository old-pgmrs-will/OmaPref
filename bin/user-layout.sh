# Shared paths for the per-user install. Sourced by install-user and uninstall-user.
# Helpers use local so they do not overwrite the caller's path.

user_layout_init() {
    if [ -z "${HOME:-}" ] || [ "$HOME" = "/" ]; then
        echo "Refusing to install without a home directory." >&2
        exit 1
    fi

    LOGICAL_HOME=${HOME%/}
    logical_data=${XDG_DATA_HOME:-$HOME/.local/share}
    logical_data=${logical_data%/}
    logical_state=${XDG_STATE_HOME:-$HOME/.local/state}
    logical_state=${logical_state%/}
    logical_bin=${HOME%/}/.local/bin

    # Reject symlink ancestors before realpath can resolve them away.
    user_layout_refuse_symlink_ancestors "$logical_bin/omapref" "$LOGICAL_HOME"
    user_layout_refuse_symlink_ancestors "$logical_data/applications/omapref.desktop" "$LOGICAL_HOME"
    user_layout_refuse_symlink_ancestors "$logical_data/icons/hicolor/scalable/apps/omapref.svg" "$LOGICAL_HOME"
    user_layout_refuse_symlink_ancestors "$logical_data/licenses/omapref/LICENSE" "$LOGICAL_HOME"
    user_layout_refuse_symlink_ancestors "$logical_state/omapref/install.manifest" "$LOGICAL_HOME"

    home_real=$(realpath -m "$LOGICAL_HOME")
    DATA_HOME=$(realpath -m "$logical_data")
    STATE_HOME=$(realpath -m "$logical_state")
    BIN_DIR=$(realpath -m "$logical_bin")

    user_layout_require_inside "$home_real" "$DATA_HOME"
    user_layout_require_inside "$home_real" "$STATE_HOME"
    user_layout_require_inside "$home_real" "$BIN_DIR"

    DEST_BIN=$BIN_DIR/omapref
    DEST_DESKTOP=$DATA_HOME/applications/omapref.desktop
    DEST_ICON=$DATA_HOME/icons/hicolor/scalable/apps/omapref.svg
    DEST_LICENSE=$DATA_HOME/licenses/omapref/LICENSE
    MANIFEST=$STATE_HOME/omapref/install.manifest
}

user_layout_require_inside() {
    local root=$1
    local candidate=$2
    case $candidate in
        "$root" | "$root"/*) ;;
        *)
            echo "Refusing a path outside the home directory: $candidate" >&2
            exit 1
            ;;
    esac
}

user_layout_allowed() {
    case $1 in
        "$DEST_BIN" | "$DEST_DESKTOP" | "$DEST_ICON" | "$DEST_LICENSE") return 0 ;;
        *) return 1 ;;
    esac
}

# An ancestor that is a symlink would make install and rm follow it.
# The final component is left for the caller: uninstall keeps a symlinked file.
# Stop at the logical home so a symlinked home directory itself is allowed.
user_layout_refuse_symlink_ancestors() {
    local cursor=$1
    local stop=$2
    cursor=$(dirname "$cursor")
    while [ "$cursor" != "$stop" ] && [ "$cursor" != "/" ] && [ -n "$cursor" ]; do
        if [ -L "$cursor" ]; then
            echo "Refusing to follow the symlink $cursor" >&2
            exit 1
        fi
        cursor=$(dirname "$cursor")
    done
}

user_layout_sha256() {
    local file=$1
    local sum digest
    if [ -L "$file" ] || [ ! -f "$file" ]; then
        echo "Not a regular file: $file" >&2
        return 1
    fi
    sum=$(sha256sum -- "$file") || return 1
    digest=${sum%% *}
    case $digest in
        *[!0-9a-f]* | '')
            echo "Checksum failed for $file" >&2
            return 1
            ;;
    esac
    if [ "${#digest}" -ne 64 ]; then
        echo "Checksum failed for $file" >&2
        return 1
    fi
    printf '%s\n' "$digest"
}

# Sets RECORD_HASH and RECORD_PATH. Returns 1 if the line is unreadable, 2 if the checksum is bad.
user_layout_split_record() {
    local line=$1
    local digest rest
    RECORD_HASH=
    RECORD_PATH=
    digest=${line%% *}
    if [ -z "$digest" ] || [ "$digest" = "$line" ]; then
        return 1
    fi
    case $digest in
        *[!0-9a-f]*) return 2 ;;
    esac
    if [ "${#digest}" -ne 64 ]; then
        return 2
    fi
    rest=${line#"$digest"}
    case $rest in
        '  '*) ;;
        *) return 1 ;;
    esac
    rest=${rest#  }
    if [ -z "$rest" ]; then
        return 1
    fi
    RECORD_HASH=$digest
    RECORD_PATH=$rest
}
