/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atrombel <atrombel@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/18 13:57:58 by atrombel          #+#    #+#             */
/*   Updated: 2026/10/05 16:56:21 by cgasser          ###   ####lausanne.ch   */
/*                                                                            */
/* ************************************************************************** */

#include "cub3D.h"
#include "atrombel.h"
#include "cgasser.h"

int	main(int argc, char **argv)
{
	t_data data;

	ft_init(&data);
	if (parser_main(&data, argv[1], argc) == 1)
		return (free_all(&data), 1);
	if (ft_game(&data) == 1)
		return (ft_kill_mlx(&data), free_all(&data), 1);
	ft_kill_mlx(&data);
	free_all(&data);
	return (0);
}
