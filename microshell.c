#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>



static	int	error(char *str)
{
	int i;

	i = 0;

	while (str[i] != '\0')
	{
		write(2, &str[i], 1);
		i++;
	}
	return (1);

}

static void fatal_error(void)
{
	error("error: fatal\n");
	exit(1);
}


static int   exec_builtin_cd(char **argv, int nb_arg)
{
	if (nb_arg != 2)
		return (error("error: cd: bad arguments\n"));
	if (chdir(argv[1]) == -1)
	{
		error("error: cd: cannot change directory to ");
		error(argv[1]);
		error("\n");
		return (1);
	}
	
	return (0);
}


int exec_cmd(char *argv[], int nb_arg, char **envp, int last_fd, int *next_fd, int has_pipe)
{
	int fd[2];
	int status_code;
	int pid;

	if (has_pipe != 0 && pipe(fd) == -1)
		fatal_error();

	pid = fork();

	if (pid == -1)
		fatal_error();


	if (pid == 0)
	{

		argv[nb_arg] = NULL;

		if (last_fd != -1 && dup2(last_fd, 0) == -1)
			fatal_error();

		if (has_pipe != 0 && dup2(fd[1], 1) == -1)
			fatal_error();


		if (last_fd != -1)
			close(last_fd);

		if (has_pipe != 0)
		{
			close (fd[0]);
			close (fd[1]);
		}


		execve(argv[0], argv, envp);


		error("error: cannot execute ");
		error(argv[0]);
		error("\n");
		exit(1);

	}

	if (last_fd != -1 && close(last_fd) == -1)
		fatal_error();

	if (has_pipe != 0 && close(fd[1]) == -1)
		fatal_error();

	if (waitpid(pid, &status_code, 0) == -1)
		fatal_error();

	if (has_pipe != 0)
		*next_fd = fd[0];
	else
		*next_fd = -1;


	if (WIFEXITED(status_code) != 0)
		return (WEXITSTATUS(status_code));

	return (1);

}


int main(int argc, char *argv[], char **envp)
{
	int	cmd_start;
	int	cmd_end;
	int	last_fd;
	int	status_code;
	int	has_pipe;
	int	nb_arg;


	cmd_start = 1;
	last_fd = -1;
	status_code = 0;


	while (cmd_start < argc)
	{
		cmd_end = cmd_start;

		while (cmd_end < argc && strcmp(argv[cmd_end], "|") != 0 && strcmp(argv[cmd_end], ";") != 0)
		{
			cmd_end++;
		}


		if (cmd_end < argc && strcmp(argv[cmd_end], "|") == 0)
			has_pipe = 1;
		else 
			has_pipe = 0;


		nb_arg = cmd_end - cmd_start;


		if (nb_arg > 0)
		{
			if (strcmp(argv[cmd_start], "cd") == 0)
				status_code = exec_builtin_cd(&argv[cmd_start], nb_arg);
			else
				status_code = exec_cmd(&argv[cmd_start], nb_arg, envp, last_fd, &last_fd, has_pipe);
		
		}


		if (has_pipe == 0 && last_fd != -1)
		{
			close(last_fd);
			last_fd = -1;
		}

		cmd_start = cmd_end + 1;
	}


	return (status_code);
}
