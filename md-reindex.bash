# bash completion for md-reindex

_md-reindex()
{
	local cur prev words cword
	_init_completion || return

	if [[ $cur == -* ]]; then
		COMPREPLY=($(compgen -W '-c --stdout -k --backup -o --outdir --verbose --quiet --help --version' -- "$cur"))
		return
	fi

	_filedir
}

complete -F _md-reindex md-reindex
