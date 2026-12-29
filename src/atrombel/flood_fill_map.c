/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   flood_fill_map.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atrombel <atrombel@student.42lausanne.c    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 13:54:54 by atrombel          #+#    #+#             */
/*   Updated: 2026/12/27 13:54:54 by atrombel         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "cub3D.h"
#include "atrombel.h"

void	check_unvisited_cells(t_data *data, char **map_tmp)
{
	int	x;
	int	y;

	x = 0;
	y = 0;
	if (!map_tmp)
		return ;
	while (map_tmp[y])
	{
		while (map_tmp[y][x])
		{
			if (map_tmp[y][x] == '0')
				flood_fill_map(data, x, y, map_tmp);
			if (data->map.map_flood_valid == false)
				return ;
			x++;
		}
		y++;
		x = 0;
	}
}

int	flood_utils(t_data *data, int x, int y, char **map)
{
	if ((data->map.map_flood_valid == false)
		|| ((y == 0 && map[y][x] == '0'))
		|| (map[y][x] != '0' && map[y][x] != '1'
		&& map[y][x] != 'N' && map[y][x] != 'S'
		&& map[y][x] != 'E' && map[y][x] != 'W' && map[y][x] != 'x')
		|| (y == data->map.map_y_max && map[y][x] == '0')
		|| (x == 0 && map[y][x] == '0'))
	{
		data->map.map_flood_valid = false;
		if (map[y][x] == '\0')
			printf("Error\nInvalid map, index line %d and column %d, "
				"char '\\0'\n", y, x);
		else
			printf("Error\nInvalid map,"
				" index line %d and column %d, char '%c'\n",
				y, x, map[y][x]);
		return (1);
	}
	return (0);
}

void	flood_fill_map(t_data *data, int x, int y, char **map)
{
	if (data->map.map_flood_valid == false)
		return ;
	if (x < 0 || y < 0 || y > data->map.map_y_max || x > (int)ft_strlen(map[y]))
	{
		data->map.map_flood_valid = false;
		printf("Error\nInvalid map, outside map at line %d column %d\n", y, x);
		return ;
	}
	if (flood_utils(data, x, y, map))
		return ;
	if ((map[y][x] == '1') || (map[y][x] == 'x'))
		return ;
	map[y][x] = 'x';
	flood_fill_map(data, x + 1, y, map);
	flood_fill_map(data, x - 1, y, map);
	flood_fill_map(data, x, y + 1, map);
	flood_fill_map(data, x, y - 1, map);
}
