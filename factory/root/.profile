# Route the local AI console seats to the authenticated gate.
if [ -t 0 ]; then
    case "$(/usr/bin/tty 2>/dev/null)" in
        /dev/tty1|/dev/ttyS0)
            export AIKERNEL_TOOLS_JSON=/etc/aikernel/tools.json
            export AIKERNEL_POLICY=/etc/aikernel/policy.conf
            exec /usr/local/bin/aik-console
            exit 1
            ;;
    esac
fi

if [ -n "${BASH:-}" ] && [ -f "$HOME/.bashrc" ]; then
    . "$HOME/.bashrc"
fi
mesg n 2>/dev/null || true
