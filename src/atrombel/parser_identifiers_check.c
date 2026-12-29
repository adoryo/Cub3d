/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parser_identifiers_check.c                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atrombel <atrombel@student.42lausanne.c    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 13:54:44 by atrombel          #+#    #+#             */
/*   Updated: 2026/12/27 13:54:44 by atrombel         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "cub3D.h"
#include "atrombel.h"

int	find_next_whitespace(char *current_line, int i)
{
	while (!((current_line[i] == ' ' || current_line[i] == '\r'
				|| current_line[i] == '\t' || current_line[i] == '\v'
				|| current_line[i] == '\f' || current_line[i] == '\n'))
		&& (current_line[i] != '\0'))
		i++;
	return (i);
}

int	space_newline_skipper(char *current_line, int i)
{
	while ((current_line[i] == ' ' || current_line[i] == '\r'
			|| current_line[i] == '\t' || current_line[i] == '\v'
			|| current_line[i] == '\f' || current_line[i] == '\n')
		&& (current_line[i] != '\0'))
		i++;
	return (i);
}

char	*map_newline_remover(char *current_line)
{
	int	i;

	i = ft_strlen(current_line);
	while (i > 0 && (current_line[i - 1] == '\n'
			|| current_line[i - 1] == '\r'))
	{
		current_line[i - 1] = '\0';
		i--;
	}
	return (current_line);
}

int	parser_identifier_check(t_data *data)
{
	char	*current_line;

	current_line = get_next_line(data->map.map_fd);
	while ((current_line))
	{
		current_line = map_newline_remover(current_line);
		if (data->map.map_started == true)
		{
			if (map_storing(current_line, data) == 1)
				return (ft_gnl_flush(data->map.map_fd),
					parser_cleanup_error(data, current_line), 1);
			if (data->map.map_ended == 1)
				return (ft_gnl_flush(data->map.map_fd), free(current_line), 0);
		}
		else
		{
			if (word_check(current_line,
					space_newline_skipper(current_line, 0), data))
				return (parser_cleanup_error(data, current_line), 1);
		}
		free(current_line);
		current_line = get_next_line(data->map.map_fd);
	}
	return (0);
}
